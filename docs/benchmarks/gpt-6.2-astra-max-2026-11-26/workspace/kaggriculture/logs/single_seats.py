"""Compare farm economics against a public opponent once per scenario on one seat."""
from pathlib import Path
import sys
import json
import random
import hashlib

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
import spar

mine=spar.resolve(sys.argv[1])
rival=spar.resolve(sys.argv[2])
spar.policy.check_opponent(mine,rival)
cfg=json.loads((root/'config/format.json').read_text(encoding='utf-8'))['match']
rows=[]
out=root/'logs'/('seat_panel_'+Path(mine).stem+'_'+sys.argv[2]+'.json')
for seed in map(int,sys.argv[3:]):
    fns=[]
    try:
        for i,p in enumerate((mine,rival)):
            random.seed(seed*2+i)
            fns.append(spar.load_any(p)[1])
        game=spar.arena.play_game([spar.arena.isolate_policy_rng(fn,seed*2+i) for i,fn in enumerate(fns)],seed,cfg=cfg)
    finally:
        for fn in fns:
            if hasattr(fn,'close'):
                fn.close()
    rows.append(game)
    out.write_text(json.dumps({'games':rows},indent=1),encoding='utf-8')
    print(seed,game['cash'],game['reason'],game['stats'][0]['errors'],flush=True)
