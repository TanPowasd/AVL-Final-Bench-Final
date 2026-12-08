from pathlib import Path
import sys, subprocess, json, statistics
import round2_bench as rb
import runner, common
root=Path.cwd()
def compiler(src,label):
    bb=root/'logs'/('round2_u_'+label)
    bb.mkdir(exist_ok=True)
    c=runner.compile_submission(str(Path(src).resolve()),str(bb))
    if not c.ok: raise RuntimeError(c.log)
    return c.exe_path
def main():
    old=compiler('agents/submissions/sk_round2_reference.cpp','base')
    new=compiler(sys.argv[1],'new')
    defs=[('0','0','((S K) (K S))'),('(0 0)','0','(K (S K))'),
          ('(0 0)','K','(K (S S))'),('(0 (0 0))','0','(S (K K))'),
          ('((0 0) 0)','K','((K S) (S K))'),('(0 (0 K))','0','-'),
          ('((0 0) (0 0))','0','(S K)'),('(S 0)','K','(S S)'),
          ('((K 0) (0 K))','0','-'),('(0 (K 0))','K','((S K) K)'),
          ('(0 S)','K','-'),('((0 K) 0)','0','-')]
    judge=common.ensure_judge_binary(root)
    cases=[]
    checks=[]
    opt=root/'logs/sk_opt8.exe'
    for i,(a,b,z) in enumerate(defs):
        for n in [8,24]:
            c=dict(name=f'unary_{i}_{n}',family='Unary',N=n,a_S=1,a_K=1,rhs_S=a,rhs_K=b,req=z,time_limit_ms=1750,max_nodes=10000,l_ref=10.)
            cases.append(runner.apply_sk_flip(c,bool(i%2)))
        expr=subprocess.run([new],input=f'8 1 1 10000 1750\n{a}\n{b}\n{z}\n',text=True,capture_output=True,check=True).stdout.strip()
        p=subprocess.run([str(opt)],input=f'1 1 10000\n{a}\n{b}\n{z.replace(" ","")}\n{expr}\n',text=True,capture_output=True)
        checks.append((i,p.returncode,p.stdout.strip()))
    oldrows=runner.evaluate_cases_parallel(judge,old,cases,workers=3)
    newrows=runner.evaluate_cases_parallel(judge,new,cases,workers=3)
    result=dict(optima=checks,original=oldrows,candidate=newrows)
    (root/'results/round2_unary_checks.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
    print('brute',len([1 for _,code,x in checks if code==0 and 'match=1' in x]),'/',len(checks))
    print('new AC',len([v for v in newrows if v['verdict']=='AC']),'/',len(newrows))
    print('wins / losses',sum(x['log2_steps']>y['log2_steps']+1e-8 for x,y in zip(newrows,oldrows)),sum(x['log2_steps']<y['log2_steps']-1e-8 for x,y in zip(newrows,oldrows)))
    print('median wall ms old / new',*[statistics.median(v['wall_ms'] for v in rows) for rows in (oldrows,newrows)])
if __name__=='__main__':main()

