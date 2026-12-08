from pathlib import Path
import json,hashlib,sys
import round2_bench as rb
import runner
root=Path.cwd()
dest=(root.parent/'submissions/sk_singularity.cpp')
name=sys.argv[1]
prdir=sys.argv[2]
def read(file): return json.loads((root/'results'/file).read_text(encoding='utf8'))
def official(folder):
    f=read(folder+'/spar.json')
    return {key:f[key] for key in ['score','ac_count','total_cases','singularity_count','max_time_ms','max_mem_mb','raw_log2_max']}
p={}
for label,folder in [('before','round2_public_before'),('before_flip','round2_public_before_flip'),('after',prdir+'_public'),('after_flip',prdir+'_flip'),('after_repeat',prdir+'_repeat')]:
    p[label]={'result':'results/'+folder+'/spar.json',**official(folder)}
suites={}
tech={}
sha=hashlib.sha256(dest.read_bytes()).hexdigest()
for k in ['development','holdout','fresh','mixed']:
    def file(t):
        return 'round2_'+(k+'_'+t if k in ['fresh','mixed'] else t+'_'+k)+'.json'
    if not (root/'results'/file(name)).exists(): continue
    a,b=read(file('reference')),read(file(name))
    assert b['sha256']==sha,(k,b['sha256'],sha)
    scores=[]
    wins=ties=losses=0
    for x,y in zip(a['cases'],b['cases']):
        assert x['name']==y['name']
        old,new=x['log2_steps'],y['log2_steps']
        scores.append(runner.compute_norm_score(new,max(.01,old)) if old or new else 50.)
        wins+=new>old+1e-4; ties+=abs(new-old)<=1e-4; losses+=new<old-1e-4
    suites[k]=dict(cases=len(scores),accepted=sum(x['verdict']=='AC' for x in b['cases']),wins=wins,ties=ties,losses=losses,paired_mean=round(sum(scores)/len(scores),4),old_result='results/'+file('reference'),new_result='results/'+file(name))
edge=read('sk_generated.json')
unary=read('round2_unary_checks.json')
tech['edge']={'checks':edge['n'],'failures':edge['wrong']}
tech['differential']=(root/'results/round2_differential.txt').read_text(encoding='utf8').strip()
tech['eight_leaf_optima']=(root/'results/sk_small_optima.txt').read_text(encoding='utf8').splitlines()
tech['unary_brute_matches']=sum(code==0 and 'match=1' in log for _,code,log in unary['optima'])
tech['unary_cases']=len(unary['candidate'])
tech['unary_accepted']=sum(x['verdict']=='AC' for x in unary['candidate'])
report={'source':'../submissions/sk_singularity.cpp','sha256':sha,'public':p,'custom_suites':suites,'paired_definition':'Uses log2(steps+1) from the previous submission as the reference in the public scoring formula, with ties counted to 0.0001. Equal scores give 50. These custom scores are not official.','checks':tech}
(root/'results/round2_verification.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
print('verified',sha)
print('public',[(v['score'],v['ac_count']) for v in p.values()])
for k, v in suites.items():print(k,v['accepted'],v['wins'],v['ties'],v['losses'],v['paired_mean'])
print(tech['differential'],tech['edge'])

