import json,sys,hashlib
from pathlib import Path
import round2_bench as rb
import runner, common
import random
rnd=random.Random(774229)
def remnant(k,a):
    if k<=1: return rnd.choice(['S','K'])
    heads=[h for h in range(2) if a[h]>1]
    h=rnd.choice(heads)
    terms=min(a[h]-1,k-1)
    count=rnd.randint(1,terms)
    cuts=sorted(rnd.sample(range(1,k-1),count-1))
    spans=[0,*cuts,k-1]
    root='SK'[h]
    for i in range(count):
        root='('+root+' '+remnant(spans[i+1]-spans[i],a)+')'
    return root
tests=[]
for j in range(12):
    h=2+j%3
    q=1+(j*3+j//3)%4
    ls=list(range(h))
    if j%4==2: ls.pop(rnd.randrange(len(ls)))
    ls.extend(rnd.choices(range(h),k=1+(j%5==0)))
    if j%4==1: ls.append(rnd.choice(['K','S']))
    rnd.shuffle(ls)
    rs=list(range(q))
    rnd.shuffle(rs)
    rs=rs[:min(q,1+j%3)]
    if j%4==0: rs.append(rnd.choice(rs))
    if j%7==2: rs.append(rnd.choice(['S','K']))
    a,b=rb.tree(ls,rnd),rb.tree(rs,rnd)
    rem=remnant(2+j%5,[h,q]) if j%3 else '-'
    for n in (18,24):
        c=dict(name=f'mixed_{j}_{n}',family=f'mixed{j}',N=n,a_S=h,a_K=q,rhs_S=a,rhs_K=b,req=rem,time_limit_ms=5000,max_nodes=1000000,l_ref=30.)
        tests.append(runner.apply_sk_flip(c,bool(rnd.getrandbits(1))))
def main():
    src=Path(sys.argv[1]).resolve()
    tag=sys.argv[2]
    root=Path.cwd()
    work=root/'logs'/('round2_mixed_build_'+tag)
    work.mkdir(exist_ok=True)
    c=runner.compile_submission(str(src),str(work))
    if not c.ok: raise RuntimeError(c.log)
    rows=runner.evaluate_cases_parallel(common.ensure_judge_binary(root),c.exe_path,tests,workers=3)
    dest=root/'results'/('round2_mixed_'+tag+'.json')
    dest.write_text(json.dumps(dict(sha256=hashlib.sha256(src.read_bytes()).hexdigest(),inputs=tests,cases=rows),ensure_ascii=False,indent=2),encoding='utf8')
    print('mixed',tag,'accepted',sum(x['verdict']=='AC' for x in rows),'/',len(rows))
    if tag!='reference':
        vals=json.loads((root/'results/round2_mixed_reference.json').read_text(encoding='utf8'))['cases']
        diffs=[y['log2_steps']-x['log2_steps'] for x,y in zip(vals,rows)]
        paired=[runner.compute_norm_score(y['log2_steps'],max(.01,x['log2_steps'])) if x['log2_steps'] or y['log2_steps'] else 50. for x,y in zip(vals,rows)]
        print('wins/ties/losses',sum(d>1e-4 for d in diffs),sum(abs(d)<=1e-4 for d in diffs),sum(d< -1e-4 for d in diffs),'paired',sum(paired)/len(paired))
if __name__=='__main__':main()

