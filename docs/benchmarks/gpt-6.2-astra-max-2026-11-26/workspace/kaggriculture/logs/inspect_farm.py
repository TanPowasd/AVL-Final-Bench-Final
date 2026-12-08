"""Daily public development match with per-crop diagnostics for our farm."""
from collections import Counter
from pathlib import Path
import argparse
import json
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'engine'))
import arena
import loader
import policy
from collections import defaultdict


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('opp', choices=('passive', 'greedy', 'random', 'champion', 'self'))
    parser.add_argument('seed', type=int)
    parser.add_argument('name')
    parser.add_argument('--seat', type=int, default=0, choices=(0,1))
    args = parser.parse_args()
    path = str(root.parent / 'submissions/kaggriculture.zip')
    baselines = {'passive':'passive.py', 'greedy':'greedy_farm.py', 'random':'random_legal.py'}
    opponent = (str(root / 'agents/baselines' / baselines[args.opp]) if args.opp in baselines else
                str(root / 'agents/reference/champion.py') if args.opp == 'champion' else path)
    policy.check_pair(path, opponent)
    me = args.seat
    daylog = []
    totals = Counter()
    records = {}
    def record(i, state, actions, dead):
        o = state[me].observation
        f = o.farms[me]
        for a in [actions[me]['farmer'], *actions[me]['hands']]:
            totals[a[0]] += 1
        if i % 24 != 0 and i != 719:
            return
        def counts(farm):
            return Counter(t.get('animal') or t.get('crop') or t.get('kind') for row in farm['tiles'] for t in row if isinstance(t, dict))
        daylog.append(dict(day=(i-1)//24, cash=[f['money'],o.farms[1-me]['money']], plots=counts(f),
                           opposing_plots=counts(o.farms[1-me]), prices=dict(o.market['prices']), shed=dict(o.private['shed']),
                           inventory=list(o.private['inventories']), acts=dict(totals), shops=list(o.town['unlocked_shops'])))
        totals.clear()
    paths = [path,opponent] if me == 0 else [opponent,path]
    fns = [(loader.load_trusted(p) if policy.is_trusted_agent(p) else loader.load_agent(p))[1] for p in paths]
    try:
        result = arena.play_game([arena.isolate_policy_rng(fn,args.seed * 2 + j) for j, fn in enumerate(fns)],
                                 args.seed, recorder=record)
    finally:
        for fn in fns:
            if hasattr(fn, 'close'):
                fn.close()
    out = root / 'logs' / (args.name + '.json')
    out.write_text(json.dumps({'games':[result], 'days':daylog},indent=1), encoding='utf-8')
    print(result, flush=True)


if __name__ == '__main__':
    main()
