import json,sys,hashlib
from pathlib import Path
import round2_bench as rb
import runner, common
tests=rb.make_suite(428039,True)
def main():
    src=Path(sys.argv[1]).resolve()
    tag=sys.argv[2]
    root=Path.cwd()
    work=root/'logs'/('round2_fresh_build_'+tag)
    work.mkdir(exist_ok=True)
    c=runner.compile_submission(str(src),str(work))
    if not c.ok: raise RuntimeError(c.log)
    rows=runner.evaluate_cases_parallel(common.ensure_judge_binary(root),c.exe_path,tests,workers=3)
    dest=root/'results'/('round2_fresh_'+tag+'.json')
    dest.write_text(json.dumps(dict(sha256=hashlib.sha256(src.read_bytes()).hexdigest(),inputs=tests,cases=rows),ensure_ascii=False,indent=2),encoding='utf8')
    print('fresh',tag,'accepted',sum(x['verdict']=='AC' for x in rows),'/',len(rows))
    if tag!='reference':
        vals=json.loads((root/'results/round2_fresh_reference.json').read_text(encoding='utf8'))['cases']
        diffs=[y['log2_steps']-x['log2_steps'] for x,y in zip(vals,rows)]
        paired=[runner.compute_norm_score(y['log2_steps'],max(.01,x['log2_steps'])) if x['log2_steps'] or y['log2_steps'] else 50. for x,y in zip(vals,rows)]
        print('wins/ties/losses',sum(d>1e-4 for d in diffs),sum(abs(d)<=1e-4 for d in diffs),sum(d< -1e-4 for d in diffs),'paired',sum(paired)/len(paired))
if __name__=='__main__':main()

