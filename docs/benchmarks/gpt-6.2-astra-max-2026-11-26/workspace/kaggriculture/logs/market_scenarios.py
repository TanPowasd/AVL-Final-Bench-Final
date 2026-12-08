"""Offline sensitivity experiment. Hold a public replay's farm and shipments fixed,
then reprice both farms through the normal market. Live spar is the acceptance test.
"""
from collections import Counter
import argparse
import copy
import gzip
import json
from pathlib import Path
import pickle
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'engine'))
import arena
import rules

def capture(seed):
    cached=ROOT/'logs'/f'public_shipments_{seed}.pkl.gz'
    if cached.exists():
        with gzip.open(cached,'rb') as f: return pickle.load(f)
    path=ROOT/'replays'/f'replay_seed{seed}_fw.json'
    doc=json.loads(path.read_text(encoding='utf-8'))
    assert doc['meta']['end_reason']=='cash' and len(doc['frames'])==719
    state,env=arena.new_game(arena.DEFAULT_CONFIG,seed)
    opponent=state[0].observation.farms[1]
    old=rules._commit_unit
    def commit(op,item,price,farm,private,market,shed_capacity=100):
        ok=old(op,item,price,farm,private,market,shed_capacity)
        if ok and farm is opponent and op in ('SELL','BUY_PRODUCT'):
            amounts[op,item]+=1
            cashflow[0]+=price if op=='SELL' else -price
        return ok
    rules._commit_unit=commit
    result=[]
    try:
        for step,frame in enumerate(doc['frames']):
            amounts=Counter()
            cashflow=[0]
            for i,s in enumerate(state):
                s.observation.step=step
                s.action=frame['act'][i]
            snap=copy.deepcopy(opponent)
            town=list(state[0].observation.town['unlocked_shops'])
            rules.interpreter(state,env)
            assert all(f['money']==frame['p'][i]['money'] for i,f in enumerate(state[0].observation.farms))
            orders=[]
            for order in frame['act'][1].get('market',[]):
                if len(order)>=2 and order[0] in ('SELL','BUY_PRODUCT'):
                    key=(order[0],order[1])
                    n=min(amounts[key],int(order[2]) if len(order)>2 else 1)
                    amounts[key]-=n
                    orders.append([*key,n])
                else: orders.append(['SELL','WHEAT',0])
            assert not any(amounts.values())
            result.append((snap,town,orders,opponent['money']-snap['money']-cashflow[0]))
    finally:
        rules._commit_unit=old
    with gzip.open(cached,'wb',compresslevel=2) as f: pickle.dump(result,f)
    return result

def test(entry,seed,tape,trace=None):
    state,env=arena.new_game(arena.DEFAULT_CONFIG,seed)
    obs=state[0].observation
    priv=state[1].observation.private
    cash=3000
    agent=entry.Agent()
    for step,(snap,town,orders,fixed) in enumerate(tape):
        rival=dict(snap)
        rival['tiles']=[[dict(t) if isinstance(t,dict) else t for t in row] for row in snap['tiles']]
        rival['money']=cash
        obs.farms[1]=rival
        obs.town['unlocked_shops']=town[:]
        state[1].observation.step=obs.step=step
        state[0].action=agent.act(obs)
        state[1].action={'farmer':['PASS'],'hands':[],'market':orders}
        priv['shed']={item:0 for item in rules.PRODUCTS}
        for op,item,n in orders:
            if op=='SELL': priv['shed'][item]+=n
        # Shipments and operating costs are fixed. The opponent receives the
        # scenario's actual new sale prices, even if the counterfactual is insolvent.
        rival['money']=cash+1000000
        rules.interpreter(state,env)
        cash=rival['money']-1000000+fixed
        if trace is not None and (step%24==23 or step==718):
            f=obs.farms[0]
            crops=Counter(t.get('animal') or t.get('crop') or t.get('kind') for row in f['tiles'] for t in row if isinstance(t,dict))
            trace.append(dict(day=step//24,cash=[round(f['money']),round(cash)],plots=crops,
                land=len(f['unlocked_quadrants']),rents={k:round(agent.forecast.project_score(k)) for k in agent.forecast.plans}))
    return [int(obs.farms[0]['money']),int(cash)]

if __name__=='__main__':
    arg=argparse.ArgumentParser()
    arg.add_argument('source',type=Path)
    arg.add_argument('tag')
    arg.add_argument('seeds',type=int,nargs='+')
    arg.add_argument('--openings',action='store_true')
    a=arg.parse_args()
    sys.path.insert(0,str(a.source.resolve()))
    import main as entry
    import planner
    tapes={s:capture(s) for s in a.seeds}
    # land, sheep, cow, goose, melon, berry, wheat, carrot
    sets=[None]
    if a.openings: sets.extend([
        (0,2,0,0,21,0,2,0),(0,3,0,0,16,0,5,0),(0,4,0,0,10,0,8,0),
        (0,1,1,0,22,0,1,0),(0,2,1,0,17,0,5,0),(0,2,1,1,14,0,5,2),
        (0,2,0,2,15,0,6,0),(0,1,1,3,12,0,6,2),(0,1,0,5,10,0,8,1),
        (0,0,2,4,10,0,7,2),(0,3,1,1,8,1,8,3),(0,1,1,1,19,0,3,0),
        (0,2,2,1,7,1,8,4),(0,2,1,2,10,0,8,2),(0,0,0,7,8,0,8,2),
        (0,0,3,0,18,0,4,0),(0,0,1,2,21,0,1,0),(0,0,0,0,25,0,0,0),
        (1,0,0,0,21,0,23,6),(1,1,0,0,15,0,13,12)])
    table=[]
    for su in sets:
        if su is not None:
            planner.OPEN_LAND=bool(su[0])
            planner.OPENING=tuple(p for p,n in zip(('SHEEP','COW','GOOSE','MELON','STRAWBERRY','WHEAT','CARROT'),su[1:]) for _ in range(n))
        games=[test(entry,s,tapes[s]) for s in a.seeds]
        margin=sum(m-r for m,r in games)/len(games)
        table.append(dict(opening=su,seeds=a.seeds,games=games,margin=margin))
        print(su,games,round(margin),flush=True)
        (ROOT/'logs'/('scenarios_'+a.tag+'.json')).write_text(json.dumps(table),encoding='utf-8')
