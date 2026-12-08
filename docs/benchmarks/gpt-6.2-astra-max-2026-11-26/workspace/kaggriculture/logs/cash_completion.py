"""Finish specified public matches with a larger clock pool and record both original timings."""
from pathlib import Path
import hashlib,json,random,sys

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
import spar
path=spar.resolve(sys.argv[1])
champ=spar.resolve('champion')
spar.policy.check_opponent(path,champ)
cfg=dict(json.loads((root/'config/format.json').read_text(encoding='utf8'))['match'])
cfg['overageBudgetS']=300.
digest=hashlib.sha256(Path(path).read_bytes()).hexdigest()
rows=[]
for pair in sys.argv[3:]:
    seed,seat=map(int,pair.split(':'))
    names=[path,champ] if seat==0 else [champ,path]
    fs=[]
    try:
        for i,n in enumerate(names):
            random.seed(seed*2+i);fs.append(spar.load_any(n)[1])
        g=spar.arena.play_game([spar.arena.isolate_policy_rng(f,seed*2+i) for i,f in enumerate(fs)],seed,cfg)
    finally:
        for f in fs:
            if hasattr(f,'close'):f.close()
    rows.append({'seat':seat,**g})
    out=root/'logs'/('cash_finish_'+sys.argv[2]+'.json')
    out.write_text(json.dumps(dict(sha256=digest,overage_per_seat=300,games=rows),indent=1),encoding='utf8')
    print(seed,seat,g['cash'][seat],g['cash'][1-seat],g['reason'],g['stats'][seat]['overage_used_s'],flush=True)
