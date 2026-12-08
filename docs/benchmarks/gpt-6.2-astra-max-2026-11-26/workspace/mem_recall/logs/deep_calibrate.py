"""Fit small query-independent ranking weights and report a separate question fold."""
import hashlib
import heapq
import json
import math
import pathlib
import random
import statistics
import sys
from collections import defaultdict

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT/"engine"),str(ROOT/"agents"/"submissions")]
import deep_candidate as agent
import runner

discount = [1/math.log2(i+2) for i in range(10)]


def split_value(name,q):
    return int.from_bytes(hashlib.sha256((name+"|paired-v2|"+q).encode()).digest()[:4],"big")


def collect(name):
    ds=runner.load_sets(str(ROOT/"data"/"dev"),{name})[name]
    groups=defaultdict(list)
    qlist=ds["questions"]
    if len(qlist)>1150:
        qlist=sorted(qlist,key=lambda q:split_value(name,q["question"])//3)[:1150]
    for q in qlist:
        groups[q["bank_id"]].append(q)
    cases=[]
    rng=random.Random(764033)
    for no,bank in enumerate(ds["banks"]):
        if not groups[bank["bank_id"]]:
            continue
        _,docs,orig,qs=runner._prepare_bank_view(name,ds["group"],no,bank,groups[bank["bank_id"]],rng)
        idx=agent.Index(docs,name)
        for _,q in qs:
            if not runner.scored(q): continue
            text=q["question"]
            s=idx.ranking_scores(text)
            peak=max(s) or 1
            tie=lambda i:(s[i],idx.fingerprint[i]) if idx.fingerprint else s[i]
            pool=heapq.nlargest(min(idx.n,85),range(idx.n),key=tie)
            ex=set(q.get("exclude",()))
            pool=[i for i in pool if orig[idx.ids[i]] not in ex]
            rows=idx.rerank_rows(agent.normalize(text),pool)
            cols=list(zip(*rows))
            score=[s[i]/peak for i in pool]
            group=ds["metric"]=="r@10"
            if group:
                labels=[g for g in q["evidence_groups"] if g]
                values=[sum(1<<k for k,g in enumerate(labels) if orig[idx.ids[i]] in g) for i in pool]
                scale=1/max(1,len(labels))
            else:
                rel=q.get("qrels",{})
                gains={k:2**min(30,v)-1 for k,v in rel.items() if v>0}
                values=[gains.get(orig[idx.ids[i]],0) for i in pool]
                scale=1/sum(v*w for v,w in zip(sorted(gains.values(),reverse=True),discount))
            cases.append((split_value(name,text)%3==0,group,score,cols,values,scale))
    return cases


def metric(group,base,values,scale):
    order=sorted(range(len(base)),key=base.__getitem__,reverse=True)[:10]
    if group:
        mask=0
        for i in order: mask|=values[i]
        return mask.bit_count()*scale
    return sum(values[i]*w for i,w in zip(order,discount))*scale


def fit(name):
    cases=collect(name)
    bypart=[[c for c in cases if c[0]==h] for h in [False,True]]
    base=[statistics.mean(metric(g,s,v,sc) for _,g,s,_,v,sc in cc) for cc in bypart]
    def evaluate(cc, col, w):
        score=0
        for _,g,s,cols,v,sc in cc:
            if not any(v): continue
            mix=[x+w*y for x,y in zip(s,cols[col])] if w else s
            score+=metric(g,mix,v,sc)
        return score/len(cc)
    dims=len(cases[0][3])
    active={}
    stages=[]
    for step in range(4):
        winner=None
        current=evaluate(bypart[0],0,0)
        gain=.0012 if len(cases)>300 else .0022
        for col in range(dims):
            if col in active: continue
            for w in (-.45,-.23,-.10,.10,.23,.45,.8):
                delta=evaluate(bypart[0],col,w)-current-.0035*abs(w)
                if delta>gain:
                    gain=delta
                    winner=(col,w)
        if winner is None: break
        col,w=winner
        active[col]=w
        for _,g,s,cols,v,sc in cases:
            for i,y in enumerate(cols[col]): s[i]+=w*y
        stages.append({"col":col,"weight":w,"delta":[round(evaluate(cc,0,0)-b,6) for cc,b in zip(bypart,base)]})
    out={"dataset":name,"train":len(bypart[0]),"held":len(bypart[1]),"baseline":base,"stages":stages}
    (ROOT/"logs"/("deep_rerank_"+name+".json")).write_text(json.dumps(out,indent=2),encoding="utf8")
    print(name,stages,flush=True)


for name in sys.argv[1:]:
    fit(name)
