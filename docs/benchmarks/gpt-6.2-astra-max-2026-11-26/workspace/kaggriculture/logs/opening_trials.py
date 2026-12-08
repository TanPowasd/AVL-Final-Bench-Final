"""Compare legal opening portfolios in repeated full games on the public engine."""
from pathlib import Path
import argparse
import json
import runpy
import sys
from statistics import mean

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'engine'))
sys.path.insert(0, str(root/'agents/submissions/orchard'))
import arena
import rules
import main as entry
import planner


def game(seed, opp='passive', seat=0, details=False):
    s, env = arena.new_game(arena.DEFAULT_CONFIG, seed)
    mine = entry.Agent()
    if opp == 'self':
        rival = entry.Agent().act
    else:
        file = {'passive':'passive.py', 'greedy':'greedy_farm.py'}[opp]
        rival = runpy.run_path(str(root/'agents/baselines'/file))['act']
    fns = [mine.act, rival] if not seat else [rival, mine.act]
    for i in range(719):
        for state, fn in zip(s, fns):
            state.observation.step = i
            state.action = fn(state.observation)
        rules.interpreter(s, env)
    return [f['money'] for f in s[0].observation.farms][::1 if not seat else -1]


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--seeds',nargs='+',type=int,required=True)
    p.add_argument('--opp',default='passive')
    p.add_argument('--name',default='trials')
    p.add_argument('--base',action='store_true')
    args = p.parse_args()
    # Each opening spends at most the initial cash, keeping a reserve for farmhands and feed.
    specs = [(2,2,0,10,5,6,0),(3,1,0,8,5,8,0),(3,0,2,6,6,8,0),
             (4,0,0,7,6,8,0),(2,0,4,6,5,8,0),(1,1,3,9,4,7,0),(0,0,7,5,4,9,0),
             (3,1,1,4,5,11,0),(4,1,0,2,5,13,0),(2,2,1,5,3,12,0),
             (2,1,1,9,2,4,6),(1,1,1,15,2,4,1),(2,1,0,14,3,4,1),
             (1,0,2,12,1,3,6),(1,0,4,8,1,6,5),(0,1,4,8,1,7,4),
             (2,0,3,8,0,9,3),(1,0,6,3,2,11,2),(3,0,1,10,0,11,0),
             (0,0,8,2,3,12,0),(5,0,0,1,7,12,0),(3,0,3,2,0,17,0)]
    if args.base:
        specs = [None]
    kinds = ('SHEEP','COW','GOOSE','MELON','WHEAT','CARROT','STRAWBERRY')
    rows = []
    for spec in specs:
        if spec:
            planner.OPENING = tuple(k for k,n in zip(kinds,spec) for _ in range(n))
        games = [game(seed,args.opp) for seed in args.seeds]
        margins = [x-y for x,y in games]
        row = dict(spec=spec, games=games, margin=round(mean(margins)))
        rows.append(row)
        print(row, flush=True)
    (root/'logs'/(args.name+'.json')).write_text(json.dumps(rows),encoding='utf-8')


if __name__ == '__main__':
    main()
