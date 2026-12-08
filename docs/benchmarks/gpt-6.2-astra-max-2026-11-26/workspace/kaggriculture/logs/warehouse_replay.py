from collections import Counter
from pathlib import Path
import json,sys
from cash_replay_lab import ROOT,arena,rules

def audit(path):
    doc=json.loads(path.read_text(encoding='utf-8'))
    seed=doc['meta']['seed']
    state,env=arena.new_game(arena.DEFAULT_CONFIG,seed)
    farms=state[0].observation.farms
    obs=state[0].observation
    counts=[Counter(),Counter()]; value=[Counter(),Counter()]
    def lost(i,inv,room):
        for p,n in inv.items():
            miss=max(n-room,0)
            room=max(0,room-n)
            counts[i][p]+=miss
            value[i][p]+=miss*obs.market['prices'].get(p,0)
        return room
    orig=rules._apply_unit_action
    def unit(farm,priv,who,act,*args):
        if act==['DROP'] and rules._is_shed_adjacent(rules._farmer_position(farm,who),10):
            lost(int(farm is farms[1]),priv['inventories'][who],100-sum(priv['shed'].values()))
        return orig(farm,priv,who,act,*args)
    old=rules._drop_inventories_to_shed
    def transfer(priv,cap):
        room=cap-sum(priv['shed'].values());i=int(priv is state[1].observation.private)
        for inv in priv['inventories']: room=lost(i,inv,room)
        return old(priv,cap)
    rules._apply_unit_action=unit;rules._drop_inventories_to_shed=transfer
    try:
        for step,f in enumerate(doc['frames']):
            assert f['t']==step+1
            for i,s in enumerate(state):
                s.observation.step=step;s.action=f['act'][i]
            rules.interpreter(state,env)
        assert [r['money'] for r in farms]==doc['meta']['final_cash']
    finally: rules._apply_unit_action=orig;rules._drop_inventories_to_shed=old
    return dict(seed=seed,units=counts,quote=value,totals=[sum(c.values()) for c in value])

out=[]
for n in sys.argv[1:]:
    r=audit(ROOT/'replays'/('replay_seed'+n+'_fw.json'));out.append(r);print(n,r['totals'],dict(+r['units'][0]),flush=True)
(ROOT/'logs'/'warehouse_study.json').write_text(json.dumps(out),encoding='utf8')
