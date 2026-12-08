"""Paired component comparisons on anonymous public banks. No text or labels are shipped."""
import collections
import hashlib
import heapq
import itertools
import json
import math
import pathlib
import random
import statistics
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"engine"))
sys.path.insert(0,str(ROOT/"agents"/"submissions"))
import runner
import deep_d as agent


def fold(name, text):
    return int.from_bytes(hashlib.sha256((name+"|paired-v2|"+text).encode()).digest()[:4],"big")%3 == 0


def measure(name):
    ds = runner.load_sets(str(ROOT/"data"/"dev"),{name})[name]
    questions = collections.defaultdict(list)
    for q in ds["questions"]:
        questions[q["bank_id"]].append(q)
    rng = random.Random(764033)
    results = []
    names = []
    for no,bank in enumerate(ds["banks"]):
        if not questions[bank["bank_id"]]:
            continue
        _,docs,orig,qs = runner._prepare_bank_view(name,ds["group"],no,bank,questions[bank["bank_id"]],rng)
        idx = agent.Index(docs,name)

        for _,q in qs:
            if not runner.scored(q):
                continue
            text = q["question"]
            base = idx.ranking_scores(text)
            qtext=agent.normalize(text)
            if name in {"scidocs","convomem","arguana","MedicalRetrieval","MMarcoRetrieval","membench","lme"}:
                shortlist=heapq.nlargest(min(85,idx.n),range(idx.n),key=lambda i:(base[i],idx.fingerprint[i]) if idx.fingerprint else base[i])
                idx.rerank(qtext,shortlist,base)
            feat={"ql":agent.query_likelihood(idx,qtext)}
            if idx.translation:
                feat["translate"]=idx.translation.score(idx,qtext)
            if name.startswith("cpzh"):
                feat["cover"]=agent.query_coverage(idx,qtext)
            names = list(feat)
            cols = [base,*feat.values()]
            candidates = set()
            for col in cols:
                candidates.update(heapq.nlargest(min(120,len(docs)),range(len(docs)),key=col.__getitem__))
            bounds = [max(col) or 1 for col in cols]
            ex = set(q.get("exclude",()))
            rows = [(orig[idx.ids[i]],tuple(col[i]/v for col,v in zip(cols,bounds))) for i in candidates if orig[idx.ids[i]] not in ex]
            results.append((fold(name,text),rows,q))
    if not names:
        return
    weights = (0,.10,.25,.50,1.0,1.8)
    def evaluate(combo, part):
        total = []
        weights2 = list(enumerate(combo,1))
        for held,rows,q in results:
            if part is not None and held!=part:
                continue
            rank=heapq.nlargest(10,rows,key=lambda r:r[1][0]+sum(r[1][j]*w for j,w in weights2))
            total.append(runner.score_q(q,[r[0] for r in rank],ds["metric"])[ds["metric"]])
        return statistics.mean(total)
    base = (0,)*len(names)
    b0,b1 = evaluate(base,False),evaluate(base,True)
    choices=[]
    main={}
    for j,k in enumerate(names):
        options = [tuple(w if m==j else 0 for m in range(len(names))) for w in weights]
        best = max(options,key=lambda p:evaluate(p,False) - .0006*sum(p))
        choices.append(best[j])
        main[k] = [best[j],round(evaluate(best,False)-b0,5),round(evaluate(best,True)-b1,5)]
    # One short coordinate pass; held-out labels are not used in this choice.
    for j,k in enumerate(names):
        bestscore = -1
        for w in weights:
            trial=choices[:];trial[j]=w
            score=evaluate(trial,False)-.0008*sum(trial)
            if score>bestscore:
                sel,bestscore=w,score
        choices[j]=sel
    out={"names":names,"n":len(results),"held_out":sum(h for h,r,q in results),"base":[b0,b1],
         "single":main,"mix":choices,"mix_score":[evaluate(choices,False),evaluate(choices,True)]}
    (ROOT/"logs"/("deep_channels_"+name+".json")).write_text(json.dumps(out,indent=2),encoding="utf8")
    print(name,main,"mix",choices,[round(a-b,5) for a,b in zip(out["mix_score"],out["base"])],flush=True)


for dataset in sys.argv[1:]:
    measure(dataset)
