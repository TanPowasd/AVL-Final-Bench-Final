from pathlib import Path
import sys
p=Path('agents/submissions')
t=(p/('sk_round2_'+sys.argv[2]+'.cpp')).read_text(encoding='utf8')
t=t.replace('    void findFeasible() {',Path('logs/round2_shared.inc').read_text(encoding='ascii')+'\n    void findFeasible() {')
t=t.replace('    search.run();\n    cout', '''    search.run();
    auto finish=start+chrono::milliseconds(max(1,int(tl*(tl>=1500 ? .957 : .92))-8));
    search.finishShared(finish);
    cout''')
(p/('sk_round2_'+sys.argv[1]+'.cpp')).write_text(t,encoding='utf8')

