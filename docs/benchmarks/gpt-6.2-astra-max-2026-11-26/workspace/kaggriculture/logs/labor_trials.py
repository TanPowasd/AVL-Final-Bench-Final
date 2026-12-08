"""Sensitivity of our own crew budget to market competition, using legal mirror matches."""
import inspect
import json
from pathlib import Path
from statistics import mean
import sys
import random
from opening_trials import game, planner
import routing

text=inspect.getsource(routing.distribute)
seeds=random.Random(3891471).sample(range(1,2**31),12)
rows=[]
for cap,weight in [(15,1),(14,1.45),(13,2),(12,2.3),(16,.75)]:
    source=text.replace('cap = 15 if day > 6',f'cap = {cap} if day > 6')
    source=source.replace('1.6 if day < 6 else 1.0',f'1.6 if day < 6 else {weight}')
    namespace=dict(vars(routing))
    exec(source,namespace)
    planner.distribute=namespace['distribute']
    games=[game(seed,'self') for seed in seeds]
    row={'cap':cap,'weight':weight,'mean':mean((x+y)/2 for x,y in games),'games':games}
    rows.append(row)
    print(cap,weight,row['mean'],flush=True)
    (Path(__file__).resolve().parent/'labor_trials.json').write_text(json.dumps(rows),encoding='utf-8')
