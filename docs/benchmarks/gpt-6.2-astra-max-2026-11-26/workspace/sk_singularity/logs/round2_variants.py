"""Construct independent experimental solvers from the frozen incumbent."""
from pathlib import Path
import sys

work = Path('agents/submissions')
base = (work / 'sk_round2_reference.cpp').read_text(encoding='utf8')


def change(old, new):
    global base
    assert base.count(old) == 1, old[:120]
    base = base.replace(old, new)


def cache():
    change('    int nfCompletions = 0;', '''    int nfCompletions = 0;
    vector<uint64_t> slow;
    // Cutoffs are scheduling hints, indexed by the structural hash. A higher
    // tier always retries the node. Only a dependency cycle proves divergence.
    void remember(int id, bool head) {
        if (slow.empty() || tier > 2 || id < atoms) return;
        uint32_t key = nodes[id].shape;
        auto& slot = slow[key & (slow.size()-1)];
        if ((slot >> 32) != key) slot = uint64_t(key) << 32;
        int shift = head ? 4 : 0;
        if (int((slot >> shift) & 15) < tier)
            slot = (slot & ~(uint64_t(15) << shift)) | (uint64_t(tier) << shift);
    }''')
    change('        u.variables = l.variables | r.variables;', '''        u.variables = l.variables | r.variables;
        if (!slow.empty() && !normal) {
            uint64_t hint = slow[u.shape & (slow.size()-1)];
            if ((hint >> 32) == u.shape) {
                u.hardWh = (hint >> 4) & 15;
                u.hardNf = hint & 15;
            }
        }''')
    change('if (fail == 2 && i++ <= whStack.size() / 2) nodes[f.id].hardWh = tier;',
           '''if (fail == 2 && i++ <= whStack.size() / 2) {
                    nodes[f.id].hardWh = tier;
                    if (i <= 12) remember(f.id,true);
                }''')
    change('if (fail == 2 && i++ <= nfStack.size() / 2) nodes[x].hardNf = tier;',
           '''if (fail == 2 && i++ <= nfStack.size() / 2) {
                    nodes[x].hardNf = tier;
                    if (i <= 12) remember(x,false);
                }''')
    change('        likely = rule.copies[1]', '        light.slow.resize(1<<17);\n        likely = rule.copies[1]')


def queue_fix():
    change('    int n, vmax, req, likely, best, bestSize = 100;', '    int n, maxLeaves, vmax, req, likely, best, bestSize = 100;')
    change(': n(n_), vmax(v)', ': n(n_), maxLeaves(n_), vmax(v)')
    change('        evaluate(id, level + 1);', '''        int activeSize = n;
        n = maxLeaves;
        evaluate(id, level + 1);
        n = activeSize;''')
    change('for (int i = 1; i <= n; ++i)\n                for (auto& row : list[i].rows)', 'for (int i = 1; i <= maxLeaves; ++i)\n                for (auto& row : list[i].rows)')
    change('            for (auto& row : duplicators.rows) use(row.id);', '''            for (auto& bank : small) for (int& id : bank) use(id);
            for (auto& row : duplicators.rows) use(row.id);''')


def portfolio():
    change('    void run() {', '''    void run() {''')
    start = base.index('    Syntax syntax;\n', base.index('int main()'))
    global_suffix = (Path('logs') / 'round2_portfolio.inc').read_text(encoding='utf8')
    change(base[start:], global_suffix)


def intensify():
    change('    void findFeasible() {', (Path('logs')/'round2_intensify.inc').read_text(encoding='utf8')+'\n    void findFeasible() {')

def rollback():
    change('    int atoms;', '''    int atoms;
    int savedPrefix = -1;
    vector<int> changed;
    void discardTail() {
        if (savedPrefix < 0 || int(nodes.size()) < savedPrefix+96) return;
        for (int x : changed) {
            auto& u=nodes[x];
            if (u.wh>=savedPrefix) { u.wh=unknown; u.ws=0; }
            if (u.nf>=savedPrefix) { u.nf=unknown; u.ns=0; }
        }
        // The table uses linear probing and contains only insertions. Removing
        // this suffix restores the exact probe chains of the saved prefix.
        for (int i=int(nodes.size())-1;i>=savedPrefix;--i) table[nodes[i].slot]=0;
        nodes.resize(savedPrefix);
        epoch=++nextEpoch;
    }''')
    change('        pastVisits += startFuel - fuel;', '''        savedPrefix=-1; changed.clear();
        pastVisits += startFuel - fuel;''')
    change('            if (collecting && f.id != root)', '''            if (f.id<savedPrefix && u.wh>=savedPrefix) changed.push_back(f.id);
            if (collecting && f.id != root)''')
    change('                if (collecting && id != root)', '''                if (id<savedPrefix && u.nf>=savedPrefix) changed.push_back(id);
                if (collecting && id != root)''')
    change('        int status = root < 0 ? 2 : e.normal(root);', '''        if (stage<=1) e.savedPrefix=int(e.nodes.size())+24;
        int status = root < 0 ? 2 : e.normal(root);''')
    change('                if (stage == 0 && prog.certified) {', '''                e.discardTail();
                if (stage == 0 && prog.certified) {''')
    change('            } else prog.level = 8;','''            } else {
                e.discardTail(); prog.level = 8;
            }''')

def dual():
    change('        n = maxLeaves;\n        evaluate(id, level + 1);', '        if (!light.slow.empty()) n = maxLeaves;\n        evaluate(id, level + 1);')
    change('homogeneous(total >= 2200', 'homogeneous(total >= 900')
    change('spines(total >= 2200', 'spines(total >= 900')
    start=base.index('    Syntax syntax;\n',base.index('int main()'))
    change(base[start:], (Path('logs')/'round2_dual.inc').read_text(encoding='utf8'))


name, *options = sys.argv[1:]
for opt in options:
    {'cache':cache,'fix':queue_fix,'portfolio':portfolio,'intensify':intensify,'rollback':rollback,'dual':dual}[opt]()
(work / ('sk_round2_'+name+'.cpp')).write_text(base, encoding='utf8')
