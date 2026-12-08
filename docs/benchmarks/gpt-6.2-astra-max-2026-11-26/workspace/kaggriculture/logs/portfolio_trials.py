from pathlib import Path
import json
from statistics import mean
import sys
from opening_trials import game, planner

KINDS = ('SHEEP','COW','GOOSE','MELON','STRAWBERRY','WHEAT','CARROT')
PORTFOLIOS = [
    (0,2,1,0,14,1,3,4), (0,2,2,0,10,0,5,6), (0,3,1,0,9,1,3,8),
    (0,2,1,1,9,4,2,6), (0,1,1,1,14,4,0,4), (0,2,0,0,15,5,0,3),
    (0,1,1,0,14,7,0,2), (0,2,1,0,10,6,0,6), (0,1,1,0,18,3,0,2),
    (0,2,0,1,17,2,0,3), (0,1,0,1,19,4,0,0), (0,0,0,0,20,5,0,0),
    (0,3,2,0,4,0,5,11), (0,3,0,2,6,2,4,8),
    (1,0,0,0,17,0,12,21), (1,0,0,0,13,3,15,19), (1,1,0,0,12,0,15,22),
    (1,1,0,0,8,3,15,23), (1,0,1,0,13,0,13,23), (1,1,1,0,4,0,17,27),
    (1,0,0,2,6,2,17,23), (1,0,0,0,8,5,14,23)]

if __name__=='__main__':
    name=sys.argv[1]
    opp=sys.argv[2]
    seeds=list(map(int,sys.argv[3:]))
    out=Path(__file__).resolve().parent / (name+'.json')
    rows=[]
    for v in PORTFOLIOS:
        planner.OPEN_LAND=bool(v[0])
        planner.OPENING=tuple(k for k,n in zip(KINDS,v[1:]) for _ in range(n))
        games=[game(s,opp) for s in seeds]
        row=dict(portfolio=v, games=games, cash=round(mean(g[0] for g in games)))
        rows.append(row)
        out.write_text(json.dumps(rows),encoding='utf-8')
        print(v,row['cash'],flush=True)
