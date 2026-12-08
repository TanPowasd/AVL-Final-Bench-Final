"""Compare complete local policy archives on reproducible fresh world seeds."""
from pathlib import Path
from statistics import mean
import json
import math
import random
import runpy
import sys

root = Path(__file__).resolve().parents[1]
archive = Path(sys.argv[1]).resolve()
sys.path[:0] = [str(archive), str(root/'engine')]
import arena
import policy
import rules
import main as entry

policy.check_agent_path(str(archive))
opp = sys.argv[2]
seed_set, n = map(int,sys.argv[3:5])
seeds = random.Random(seed_set).sample(range(1,2**31),n)
values = []
for seed in seeds:
    seats = []
    for seat in (0,1):
        state, env = arena.new_game(arena.DEFAULT_CONFIG,seed)
        mine = entry.Agent().act
        if opp == 'self':
            rival = entry.Agent().act
        else:
            path = root/'agents/baselines'/({'passive':'passive.py','greedy':'greedy_farm.py'}[opp])
            policy.check_opponent(str(archive),str(path))
            rival = runpy.run_path(str(path))['act']
        functions = (rival,mine) if seat else (mine,rival)
        for i in range(719):
            for s,fn in zip(state,functions):
                s.observation.step = i
                s.action = fn(s.observation)
            rules.interpreter(state,env)
        cash = [f['money'] for f in state[0].observation.farms]
        if seat:
            cash.reverse()
        seats.append(cash)
    values.append(seats)
games=[v for row in values for v in row]
out={'policy':archive.name,'opp':opp,'seeds':seeds,'games':values,
     'mean_cash':mean(x for x,y in games),'opp_cash':mean(y for x,y in games),
     'score':mean(50+50*math.tanh((x-y)/80096.26) for x,y in games)}
(root/'logs'/f'panel_{archive.stem}_{opp}_{seed_set}_{n}.json').write_text(json.dumps(out),encoding='utf-8')
print({k:v for k,v in out.items() if k not in ('seeds','games')},flush=True)
