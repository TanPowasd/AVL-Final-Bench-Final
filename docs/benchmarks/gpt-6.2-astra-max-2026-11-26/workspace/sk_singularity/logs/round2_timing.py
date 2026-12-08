from pathlib import Path
import subprocess,sys,json
p=Path('agents/submissions/sk_round2_balanced.cpp').read_text(encoding='utf8')
p=p.replace('    void anchorSearch(Clock::time_point stop) {','''    void anchorSearch(Clock::time_point stop) {
        cerr << "work=" << effort() << " trials=" << trials << " time=" << chrono::duration<double,milli>(Clock::now()-begin).count() << " L=" << logCount(record) << " ";''')
p=p.replace('    cout << syntax.print(search.best, swapNames)', '    cerr<<"final="<<search.effort()<<" "<<logCount(search.record)<<endl;\n    cout << syntax.print(search.best, swapNames)')
Path('logs/round2_timing.cpp').write_text(p,encoding='utf8')
subprocess.run([sys.executable,'logs/sk_cxx.py','-std=gnu++20','-O2','-pipe','logs/round2_timing.cpp','-o','logs/round2_timing.exe'],check=True)
from concurrent.futures import ThreadPoolExecutor
def run(c):
    dat=f"{c['N']} {c['a_S']} {c['a_K']} 1000000 5000\n{c['rhs_S']}\n{c['rhs_K']}\n{c['req']}\n"
    r=subprocess.run(['logs/round2_timing.exe'],input=dat,capture_output=True,text=True,check=True)
    return c['name']+' '+r.stderr.strip()
cases=json.loads(Path('config/practice_suite.json').read_text(encoding='utf8'))['cases']
cases=[c for c in cases if c['name'] in {'P1_03','P1_04','P1_05','P4_02','P5_01','P7_01'}]
import round2_bench
cases+=round2_bench.make_suite(160481,False)[2:8:2]
with ThreadPoolExecutor(max_workers=3) as pool:
    lines=list(pool.map(run,cases))
Path('results/round2_timing.txt').write_text('\n'.join(lines),encoding='utf8')
print('\n'.join(lines))

