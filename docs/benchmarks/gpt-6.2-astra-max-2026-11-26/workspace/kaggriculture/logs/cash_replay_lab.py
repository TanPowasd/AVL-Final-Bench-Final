"""Read a public match replay. Reconstruct fills and net receipts through the local rules."""
from collections import Counter
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'engine'))
import arena
import rules


def replay(path):
    doc = json.loads(path.read_text(encoding='utf-8'))
    frames = doc['frames']
    assert frames[0]['t'] == 1 and all(f['t'] == i+1 for i, f in enumerate(frames)), 'supply an every-step replay'
    seed = doc['meta']['seed']
    state, env = arena.new_game(arena.DEFAULT_CONFIG, seed)
    farms = state[0].observation.farms
    lookup = {id(f): i for i, f in enumerate(farms)}
    entries = []
    orig = rules._commit_unit
    def commit(op, item, price, farm, private, market, shed_capacity=100):
        ok = orig(op, item, price, farm, private, market, shed_capacity)
        if ok:
            i = lookup[id(farm)]
            flows[i][op+' '+item] += price
            counts[i][op+' '+item] += 1
        return ok
    rules._commit_unit = commit
    try:
        for step, frame in enumerate(frames):
            if step % 24 == 0:
                flows = [Counter(),Counter()]
                counts = [Counter(),Counter()]
                wages = [0,0]
            for i, s in enumerate(state):
                s.observation.step = step
                s.action = frame['act'][i]
            hired = [f['hires_today'] for f in farms]
            rules.interpreter(state, env)
            for i,f in enumerate(farms):
                h = f['hires_today'] if step%24!=23 else hired[i]
                wages[i] += sum(rules._hire_cost(k) for k in range(hired[i],h))
                assert abs(f['money'] - frame['p'][i]['money']) < .01, (seed,step,i,f['money'],frame['p'][i]['money'])
            if step%24==23 or step==len(frames)-1:
                crops = [Counter(t.get('crop') or t.get('animal') or t.get('kind') for r in f['tiles'] for t in r if isinstance(t,dict)) for f in farms]
                entries.append(dict(day=step//24,cash=[f['money'] for f in farms],receipts=flows,quantity=counts,wages=wages,plots=crops,shops=list(state[0].observation.town['unlocked_shops'])))
    finally:
        rules._commit_unit = orig
    return entries


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('replay',type=Path)
    ap.add_argument('--tag',default='')
    a=ap.parse_args()
    days=replay(a.replay)
    target=ROOT/'logs'/('ledger_'+a.tag+a.replay.stem+'.json')
    target.write_text(json.dumps(days),encoding='utf-8')
    for l,h in ((0,10),(10,20),(20,30)):
        rows=days[l:h]
        if not rows: continue
        for i in (0,1):
            flow=Counter()
            for d in rows: flow.update(d['receipts'][i])
            print(l,h,i,'cash',rows[-1]['cash'][i],'wage',sum(d['wages'][i] for d in rows),dict(sorted(flow.items())))
