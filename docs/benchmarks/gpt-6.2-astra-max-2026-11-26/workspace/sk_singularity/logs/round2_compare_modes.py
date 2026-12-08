from pathlib import Path
import json,sys
for kind in ['development','holdout','fresh','mixed']:
    def get(n):
        fn='round2_'+(kind+'_'+n if kind in ['fresh','mixed'] else n+'_'+kind)+'.json'
        p=Path('results')/fn
        return json.loads(p.read_text(encoding='utf8')) if p.exists() else None
    a,l,p=get('reference'),get('lift'),get('patience')
    if p is None:continue
    def report(vals):
        diffs=[y['log2_steps']-x['log2_steps'] for x,y in zip(a['cases'],vals)]
        scores=[]
        for x,y in zip(a['cases'],vals):
            u,v=x['log2_steps'],y['log2_steps']
            scores.append(100*v**.85/(u**.85+v**.85) if u or v else 50)
        return round(sum(scores)/len(scores),3),sum(v>1e-4 for v in diffs),sum(v< -1e-4 for v in diffs)
    def dense(c):
        return max(c['rhs_S'].count('('),c['rhs_K'].count('('))>=4 and all(str(c['a_'+h]-1) in c['rhs_'+h] for h in 'SK')
    blend=[q if dense(c) else b for q,b,c in zip(p['cases'],l['cases'],a['inputs'])]
    print(kind,report(l['cases']),report(p['cases']),report(blend),sum(map(dense,a['inputs'])))
