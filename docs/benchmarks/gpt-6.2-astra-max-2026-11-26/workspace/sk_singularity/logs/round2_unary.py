from pathlib import Path
import sys
p=Path('agents/submissions')
name,source=sys.argv[1:3]
base=(p/('sk_round2_'+source+'.cpp')).read_text(encoding='utf8')
base=base.replace('int main() {',Path('logs/round2_unary.inc').read_text(encoding='ascii')+'\nint main() {')
old='    auto end = start + chrono::milliseconds'
assert old in base
base=base.replace(old,'''    if (rule.arity[0]==1 && rule.arity[1]==1) {
        int t=solveUnary(syntax,rule,n,vmax,start+chrono::milliseconds(max(5,tl/8)));
        if (t>=0) {
            cout << syntax.print(t,swapNames) << '\\n';
            return 0;
        }
    }
'''+old)
(p/('sk_round2_'+name+'.cpp')).write_text(base,encoding='utf8')

