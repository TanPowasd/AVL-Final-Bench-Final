from pathlib import Path
folder=Path('agents/submissions')
p=(folder/'sk_round2_lift.cpp').read_text(encoding='utf8')
def rep(a,b):
    global p
    assert p.count(a)==1,a
    p=p.replace(a,b)
rep('''        prog.level = 8;
        auto& u = e.nodes[root];''', '''        accept(id,stage,e,root);
    }
    void accept(int id, int stage, Reducer& e, int root) {
        auto& prog=s.tree[id];
        prog.level = 8;
        auto& u = e.nodes[root];''')
rep('    void anchorSearch(Clock::time_point stop) {',Path('logs/round2_heat.inc').read_text(encoding='ascii')+'\n    void anchorSearch(Clock::time_point stop) {')
rep('        beganAnchors=true;', '''        auto anchorBegin=Clock::now();
        auto deepAt=anchorBegin+(stop-anchorBegin)*57/100;
        beganAnchors=true;''')
rep('''            if ((i&7)==0) learnCaps(anchorParent());''', '''            if ((i&7)==0 && Clock::now()>=deepAt && (expensiveRecord || logCount(record)>45)) {
                deepNeighbors();
                break;
            }
            if ((i&7)==0) learnCaps(anchorParent());''')
(folder/'sk_round2_heat.cpp').write_text(p,encoding='utf8')

