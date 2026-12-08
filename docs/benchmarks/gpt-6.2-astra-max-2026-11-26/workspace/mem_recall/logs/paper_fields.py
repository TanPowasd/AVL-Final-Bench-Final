"""Check independent title and scientific-abstract ranking signals on public queries."""
import collections
import heapq
import math
import pathlib
import random
import sys
import zlib

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/"engine"))
sys.path.insert(0, str(root/"agents"/"submissions"))
import recall_v4 as bot
import runner


def measure(name):
    ds = runner.load_sets(str(root/"data"/"dev"),{name})[name]
    _,docs,orig,questions = runner._prepare_bank_view(name,ds["group"],1,ds["banks"][0],ds["questions"],random.Random(9924))
    idx = bot.Index(docs,name)
    v = []
    inv = collections.defaultdict(list)
    for i,tf in enumerate(idx.forward):
        vec = {w:idx.idf[w]**.82*(1+math.log(f)) for w,f in tf.items()}
        length = math.sqrt(sum(x*x for x in vec.values())) or 1
        for w,x in vec.items():
            inv[w].append((i,x/length))
    title = bot.Index([{"id":d["id"],"text":t} for d,t in zip(docs,idx.titles)],"title")
    values = collections.defaultdict(lambda:[0,0])
    counts = [0,0]
    for _,q in questions:
        fold=zlib.crc32(q["question"].encode()) % 2
        counts[fold]+=1
        t=bot.normalize(q["question"])
        weights=idx.qweights(t)
        s=idx.ranking_scores(t)
        a=[0.0]*idx.n
        title.add_scores(a,weights)
        b=[0.0]*idx.n
        for w,f in weights.items():
            for i,c in inv.get(w,()):
                b[i]+=c*(.4+idx.idf[w])**.70*f
        peak=max(s) or 1
        cand=set()
        for arr in (s,a,b):
            cand.update(heapq.nlargest(110,range(idx.n),key=arr.__getitem__))
        af=peak/(max(a) or 1)
        bf=peak/(max(b) or 1)
        rows=[(orig[idx.ids[i]],s[i],a[i]*af,b[i]*bf) for i in cand]
        for w in (0,.25,.6,1.25):
            for x in (0,.3,.8,1.5):
                top=heapq.nlargest(10,rows,key=lambda e:e[1]+w*e[2]+x*e[3])
                values[w,x][fold]+=runner.ndcg10([e[0] for e in top],q["qrels"])
    best=sorted(values, key=lambda k: -sum(v/n for v,n in zip(values[k],counts)))
    print(name, "base", [round(x/n,4) for x,n in zip(values[0,0],counts)], "best",
          [(k,[round(x/n,4) for x,n in zip(values[k],counts)]) for k in best[:6]], flush=True)


for name in sys.argv[1:]:
    measure(name)
