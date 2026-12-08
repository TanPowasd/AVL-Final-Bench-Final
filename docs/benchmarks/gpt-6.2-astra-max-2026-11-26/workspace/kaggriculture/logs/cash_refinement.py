"""Select portfolios on independent public market patterns and test the shortlist live."""
import argparse
import json
import random
import sys
from statistics import mean
from market_scenarios import ROOT,capture,test

ap=argparse.ArgumentParser()
ap.add_argument('source');ap.add_argument('mode');ap.add_argument('tag')
ap.add_argument('seeds',nargs='+',type=int)
a=ap.parse_args()
sys.path.insert(0,str(ROOT/'agents/submissions'/a.source))
import main,planner,economy,routing
try: import service
except ImportError: service=None
seeds=a.seeds
tapes={s:capture(s) for s in seeds}
gen=random.Random(118741)
def default():
    return dict(rates=list(economy.VALUE_SCALE.values()),crew=routing.CREW_COST,wage=economy.HIRE_SCALE,liquid=economy.EARLY,
        land=planner.EXPANSION,option=economy.RETIRE,spec=[planner.OPENING.count(p) for p in ('SHEEP','COW','GOOSE','MELON','WHEAT','CARROT')],
        service=service.RETIRE_COST if service else 0.,clear=service.REPLANT if service else 0.)
base=default()
configs=[base]
if a.mode=='nursery':
    for n in range(76):
        g=gen.choice([4,5,6,7,7,8,8,9]); s=gen.randint(0,min(4,(2850-g*300)//500))
        c=gen.randint(0,min(4,(2850-g*300-s*500)//400))
        balance=3000-300*g-500*s-400*c
        m=gen.randint(0,max(0,min(13,(balance-55)//80)))
        w=gen.choice([0,2,4,6,9,13]);car=gen.choice([0,0,2,4,7])
        spec=[s,c,g,m,w,car]
        if sum(spec)>25: spec[-1]=max(0,25-sum(spec[:-1]))
        d={**base,'spec':spec}
        if d not in configs: configs.append(d)
elif a.mode=='weights':
    for n in range(82):
        rates=[round(v*2**gen.uniform(-.65,.65),2) for v in base['rates']]
        configs.append({**base,'rates':rates,'crew':gen.choice([1.,1.6,2.2,3.2]),'wage':gen.choice([1.05,1.4,1.75,2.0]),
            'land':gen.choice([0.,1.,1.7]),'liquid':gen.choice([.9,1.7,2.4,3.1]),'option':gen.choice([.3,.65,1.1])})
elif a.mode=='service':
    configs=[{**base,'service':s,'clear':r} for s in (.35,.65,1.,1.5,2.,3.) for r in (0,.35,.75,1.1)]
else:
    files=a.mode.split(',')
    for f in files:
        rows=json_rows=json.loads((ROOT/'logs'/('refine_'+f+'.json')).read_text())
        configs.extend(v['config'] for v in sorted(rows,key=lambda v:-v['metric'])[:9] if v['config'] not in configs)
out=[]
for d in configs:
    economy.VALUE_SCALE=dict(zip(economy.CROPS+economy.ANIMALS,d['rates']))
    routing.CREW_COST=d['crew']; economy.HIRE_SCALE=d['wage']; economy.EARLY=d['liquid']; economy.RETIRE=d['option']; planner.EXPANSION=d['land']
    planner.OPENING=tuple(p for p,n in zip(('SHEEP','COW','GOOSE','MELON','WHEAT','CARROT'),d['spec']) for _ in range(n))
    if service: service.RETIRE_COST=d['service'];service.REPLANT=d['clear']
    games=[test(main,s,tapes[s]) for s in seeds]
    diffs=sorted(x-y for x,y in games)
    metric=.70*mean(diffs)+.30*mean(diffs[:max(1,len(diffs)//3)])
    out.append(dict(config=d,seeds=seeds,games=games,margin=mean(diffs),metric=metric))
    print(len(out),round(metric),round(mean(diffs)),sum(x>0 for x in diffs),flush=True)
    (ROOT/'logs'/('refine_'+a.tag+'.json')).write_text(json.dumps(out),encoding='utf8')
