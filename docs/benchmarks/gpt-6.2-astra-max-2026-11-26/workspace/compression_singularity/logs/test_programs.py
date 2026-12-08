import json
import random
import subprocess
import sys
from pathlib import Path
from seed_suite import ROOT,vm

subprocess.run([sys.executable,'-B','logs/compile_local.py','-std=gnu++20','-O2','-pipe','logs/probe_programs.cpp','-o','logs/probe_programs.exe'],check=True)
exe=vm.ensure_vm_binary()
rows=[]
for m in [2,3,5,8,16]:
    for seed in [31,72,409]:
        r=random.Random(m*10000+seed)
        F=[[r.randrange(m) for k in range(r.randrange(2,5))] for j in range(m)]
        G=[''.join(r.choices('01',k=r.randrange(1,8))) for j in range(m)]
        def expand(z): return [k for j in z for k in F[j]]
        def output(z): return ''.join(G[j] for j in z)
        hdr=''.join(f'{G[j]} {len(F[j])} '+' '.join(map(str,F[j]))+'\n' for j in range(m))
        for mode in (0,1,2,3,4,5,6,8):
            if mode!=3:
                tasks=[(r.randrange(m),d) for d in [0,3,1,4,2,1]]
                body='';cfg=str(len(tasks))+'\n'
                for a,d in tasks:
                    z=[a]
                    for k in range(d):z=expand(z)
                    body+=output(z);cfg+=f'{a} {d}\n'
            else:
                z=root=[r.randrange(m) for _ in range(4)]
                par=0
                for k in range(4):
                    par+=len(z);z=expand(z)
                skip=r.randrange(len(z)//3);length=len(z)-skip-7
                body=output(z[skip:skip+length])
                cfg=f'{len(root)} {par} {skip} {length}\n'+' '.join(map(str,root))
            target='101'+body+'010'
            text=f'{mode} {m}\n'+hdr+cfg
            p=subprocess.check_output(['logs/probe_programs.exe'],input=text.encode()).strip()
            Path('logs/probe_target.in').write_text(f'{len(target)}\n{target}\n')
            Path('logs/probe_program.out').write_bytes(p)
            res=json.loads(subprocess.check_output([exe,'logs/probe_target.in','logs/probe_program.out','--max-prog-len','2000000','--step-limit','2000000000']))
            rows.append([m,seed,mode,res['verdict'],len(p)])
            if res['verdict']!='AC':
                Path(f'logs/probe_failure_{mode}.txt').write_text(text)
                print(rows[-1],res,flush=True)
print('Passed',sum(row[3]=='AC' for row in rows),'/',len(rows),flush=True)
Path('results/grammar_compiler_checks.json').write_text(json.dumps(rows,indent=2))
