"""Compare changes against fixed public shipments before spending a live match on them."""
import argparse
import json
import random
import sys
from statistics import mean
from market_scenarios import ROOT,capture,test

ap=argparse.ArgumentParser()
ap.add_argument('variant')
ap.add_argument('mode')
ap.add_argument('tag')
ap.add_argument('seeds',type=int,nargs='+')
a=ap.parse_args()
sys.path.insert(0,str(ROOT/'agents/submissions'/a.variant))
import main as entry
import economy
import planner
import routing

tapes={s:capture(s) for s in a.seeds}
sets=[]
names=('SHEEP','COW','GOOSE','MELON','STRAWBERRY','WHEAT','CARROT')
if a.mode=='capital':
    sets=[(e,o,h) for e in (0,.8,1.7,3.2) for o in (0,.65,1.35) for h in (.75,1.4)]
elif a.mode=='opening':
    for s,c,g,m,b in [
        (0,0,7,8,0),(0,0,8,4,0),(0,0,9,1,0),(0,0,6,12,0),(0,0,5,16,0),
        (0,0,6,8,3),(0,0,4,11,7),(0,0,4,8,10),(0,0,0,13,12),(0,0,0,8,17),
        (2,0,0,10,10),(1,0,3,12,5),(2,0,3,9,2),(3,0,2,8,1),
        (4,0,1,6,0),(5,0,0,4,0),(4,0,0,8,1),(3,0,0,15,1),
        (2,1,1,10,3),(1,3,1,8,2),(0,6,0,5,0),(0,5,1,6,0),
        (0,4,2,6,1),(0,3,3,7,1),(2,2,0,12,0),(2,3,0,7,0),
        (1,1,4,8,1),(1,1,3,9,2),(2,1,2,9,2),(1,0,5,8,2),
        (4,1,0,5,0),(3,2,0,7,0),(1,4,0,7,1),(0,2,0,15,3),
        (0,0,0,20,5),(0,0,1,14,9),(0,0,2,15,6),(0,1,1,16,5)
    ]:
        cap=2850-500*s-400*c-300*g-80*m-100*b
        wheat=min(max(0,cap//10),25-s-c-g-m-b)
        sets.append((s,c,g,m,b,wheat,0))
elif a.mode in ('rates','joint'):
    if a.mode=='rates':
        sets.append((1,)*8)
        for i in range(8):
            for x in (.62,1.35,1.85,2.5):
                row=[1.]*8
                row[i]=x
                sets.append(tuple(row))
    else:
        r=random.Random(24682427)
        for _ in range(90):
            sets.append(tuple(round(2**r.uniform(-1,1.5),2) for p in economy.CROPS+economy.ANIMALS))
elif a.mode=='cost':
    sets=[(crew,ex,h) for crew in (1.0,2.1,3.5,5.0) for ex in (0,1.7) for h in (.8,1.4,2.0)]
else: raise ValueError(a.mode)
results=[]
for spec in sets:
    if a.mode=='opening':
        planner.OPEN_LAND=False
        planner.OPENING=tuple(p for p,n in zip(names,spec) for _ in range(n))
    elif a.mode=='capital':
        economy.EARLY,economy.RETIRE,economy.HIRE_SCALE=spec
    elif a.mode=='cost':
        routing.CREW_COST,planner.EXPANSION,economy.HIRE_SCALE=spec
    else:
        economy.VALUE_SCALE=dict(zip(economy.CROPS+economy.ANIMALS,spec))
    games=[test(entry,s,tapes[s]) for s in a.seeds]
    margin=mean(x-y for x,y in games)
    results.append(dict(spec=spec,seeds=a.seeds,games=games,margin=margin))
    print(spec,round(margin),[x-y for x,y in games],flush=True)
    (ROOT/'logs'/('cash_sweep_'+a.tag+'.json')).write_text(json.dumps(results),encoding='utf-8')
