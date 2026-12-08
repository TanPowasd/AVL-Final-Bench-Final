"""Estimate the face value of goods still ready to collect after the last action."""
from pathlib import Path
from collections import Counter
from statistics import mean
import json
import random
import runpy
import sys

root=Path(__file__).resolve().parents[1]
archive=Path(sys.argv[1]).resolve()
sys.path[:0]=[str(archive),str(root/'engine')]
import arena
import policy
import rules
from main import Agent

opponent=root/'agents/baselines/greedy_farm.py'
policy.check_pair(str(archive),str(opponent))
rows=[]
for seed in random.Random(3758419).sample(range(1,2**31),int(sys.argv[2])):
    state,env=arena.new_game(arena.DEFAULT_CONFIG,seed)
    mine=Agent()
    other=runpy.run_path(str(opponent))['act']
    for step in range(719):
        for s,fn in zip(state,(mine.act,other)):
            s.observation.step=step
            s.action=fn(s.observation)
        rules.interpreter(state,env)
    o=state[0].observation
    crop=Counter()
    for row in o.farms[0]['tiles']:
        for t in row:
            if not isinstance(t,dict):
                continue
            if t.get('animal'):
                p=rules.ANIMALS[t['animal']]['product']
            elif t.get('crop') and 29-t['planted_day'] >= rules.CROPS[t['crop']]['first_yield_day']:
                p=t['crop']
            else:
                continue
            crop[p]+=t['yield_units']
    held=Counter(o.private['shed'])
    for bag in o.private['inventories']:
        held.update(bag)
    def value(items):
        return sum(rules.market_price(p,o.market['inventory'][p]+i) for p,n in items.items() if p in rules.PRODUCTS for i in range(n))
    rows.append(dict(seed=seed, cash=o.farms[0]['money'], field=crop,held=held,
                     field_value=value(crop),held_value=value(held)))
print('means cash, field value, held value',*[round(mean(r[k] for r in rows)) for k in ('cash','field_value','held_value')])
print('largest field',max(rows,key=lambda r:r['field_value']))
(root/'logs'/('terminal_'+archive.stem+'_'+str(len(rows))+'.json')).write_text(json.dumps(rows),encoding='utf-8')
