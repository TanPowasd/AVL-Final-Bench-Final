"""Inspect planned versus executed work, lost overnight cargo and cash in a full game."""
from collections import Counter
from pathlib import Path
import json
import runpy
import sys

root = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(root/'agents/submissions/orchard'), str(root/'engine')]
from main import Agent
import arena
import rules


def one(seed):
    state, env = arena.new_game(arena.DEFAULT_CONFIG, seed)
    agent = Agent()
    opposite = runpy.run_path(str(root/'agents/baselines/passive.py'))['act']
    rows = []
    cash_in, units, moves = Counter(), Counter(), Counter()
    for step in range(719):
        for s in state:
            s.observation.step = step
        o = state[0].observation
        state[0].action = a = agent.act(o)
        state[1].action = opposite(state[1].observation)
        for op in [a['farmer'],*a['hands']]:
            moves[op[0]] += 1
        for order in a['market']:
            if order[0]=='SELL':
                item,n = order[1:]
                units[item]+=n
                stock=o.market['inventory'][item]
                cash_in[item]+=sum(rules.market_price(item,stock+i) for i in range(n))
        if step % 24 == 23 or step == 718:
            h = len(o.farms[0]['hands'])
            remain = [(r.index,len(r.ops),r.ops[r.index:]) for r in agent.routes if r.index<len(r.ops)]
            bags = sum(sum(bag.values()) for bag in o.private['inventories'])
            warehouse = sum(o.private['shed'].values())
            price = o.market['prices']
            rows.append(dict(day=o.day,hired=h,planned=len(agent.routes)-1,undone=sum(n-i for i,n,_ in remain),
                             missing=Counter(op[0] for _,_,ops in remain for _,op in ops),actions=dict(moves),
                             bags=bags,shed=warehouse,overflow=max(0,bags+warehouse-100),
                             cash=o.farms[0]['money'],prices=dict(price),income=dict(cash_in),units=dict(units),
                             free=sum(t is None or isinstance(t,dict) and t.get('kind')=='WEED'
                                      for row in o.farms[0]['tiles'] for t in row)))
            moves.clear()
        rules.interpreter(state,env)
    return rows


if __name__=='__main__':
    for n in sys.argv[1:]:
        rows=one(int(n))
        out=root/'logs'/('production_'+n+'.json')
        out.write_text(json.dumps(rows,indent=1),encoding='utf-8')
        print(n,[(r['day'], r['free'],r['hired'],r['undone'],r['overflow']) for r in rows])
