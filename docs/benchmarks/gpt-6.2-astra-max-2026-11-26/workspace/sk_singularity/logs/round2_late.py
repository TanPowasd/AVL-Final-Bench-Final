from pathlib import Path
import sys
work=Path('agents/submissions')
name,source=sys.argv[1:3]
p=(work/('sk_round2_'+source+'.cpp')).read_text(encoding='utf8')
def sub(a,b):
    global p
    assert p.count(a)==1,a
    p=p.replace(a,b)
anchor=Path('logs/round2_anchor.inc').read_text(encoding='ascii').replace('if (s.tree[t].size+s.tree[b.side].size>n) break;', 'if (b.side<0 || s.tree[t].size+s.tree[b.side].size>n) break;')
sub('    void findFeasible() {',anchor+'\n    void findFeasible() {')
sub('    int n, vmax, req, likely, best, bestSize = 100;','''    int n, maxLeaves, vmax, req, likely, best, bestSize = 100;
    vector<pair<int,int>> deferred;
    bool expensiveRecord=false;
    Clock::time_point lastGain;''')
sub(': n(n_), vmax(v)',': n(n_), maxLeaves(n_), vmax(v)')
sub('        likely = rule.copies[1]', '        lastGain=start;\n        likely = rule.copies[1]')
sub('            recordTier = stage;','''            recordTier = stage;
            expensiveRecord |= stage>=2;
            lastGain=Clock::now();''')
sub('        evaluate(id, level + 1);','''        if (s.tree[id].size>n) deferred.push_back({id,level+1});
        else evaluate(id, level+1);''')
sub('            for (auto& q : todo) for (auto& row : q) use(row.id);','''            for (auto& q : todo) for (auto& row : q) use(row.id);
            for (auto& row : deferred) use(row.first);
            for (auto& bank : small) for (int& id : bank) use(id);''')
sub('for (int i = 1; i <= n; ++i)\n                for (auto& row : list[i].rows)','for (int i = 1; i <= maxLeaves; ++i)\n                for (auto& row : list[i].rows)')
sub('        seedAnchors();\n        for (int size=4;','''        if (int(s.tree.size())>Syntax::maxTrees-60000) compact();
        for (auto [id,stage]:deferred) {
            evaluate(id,stage);
            if (!live()) return;
        }
        deferred.clear();
        seedAnchors();
        for (int size=4;''')
sub('            uint64_t used = effort()-initialWork;','''            if (full>8 && n==full && (batch&7)==0) {
                auto now=Clock::now();
                double fraction=chrono::duration<double>(now-begin).count()/
                                chrono::duration<double>(end-begin).count();
                double silence=chrono::duration<double>(now-lastGain).count()/
                               chrono::duration<double>(end-begin).count();
                if (fraction>(expensiveRecord ? .87 : .69) && (silence>.11 || fraction>.91)) {
                    anchorSearch(end);
                    return;
                }
            }
            uint64_t used = effort()-initialWork;''')
(work/('sk_round2_'+name+'.cpp')).write_text(p,encoding='utf8')

