from pathlib import Path
import sys
name=sys.argv[1]
work=Path('agents/submissions')
base=(work/('sk_round2_'+sys.argv[2]+'.cpp')).read_text(encoding='utf8')
fragment=Path('logs/round2_anchor.inc').read_text(encoding='ascii')
fragment=fragment.replace('if (s.tree[t].size+s.tree[b.side].size>n) break;', 'if (b.side<0 || s.tree[t].size+s.tree[b.side].size>n) break;')
base=base.replace('    void findFeasible() {',fragment+'\n    void findFeasible() {')
fraction=int(sys.argv[3])
if sys.argv[2]=='dual':
    base=base.replace('        search.run();','''        auto broad=search.end;
        if (lane==1 && n>8) {
            auto now=Clock::now();
            stop=now+(broad-now)*FRACTION/100;
            search.end=stop;
            for (auto* e:{&search.light,&search.heavy,&search.eager,&search.symbolic}) e->end=stop;
        }
        search.run();
        if (lane==1 && n>8) search.anchorSearch(broad);'''.replace('FRACTION',str(fraction)))
else:
    base=base.replace('rule, start, end);\n    search.run();','rule, start, n<=8 ? end : start+(end-start)*'+str(fraction)+'/100);\n    search.run();\n    if (n>8) search.anchorSearch(end);')
(work/('sk_round2_'+name+'.cpp')).write_text(base,encoding='utf8')

