from pathlib import Path
import sys
work=Path('agents/submissions')
name,source,*opts=sys.argv[1:]
base=(work/('sk_round2_'+source+'.cpp')).read_text(encoding='utf8')
def rep(a,b):
    global base
    assert a in base,a
    base=base.replace(a,b)
if 'speed' in opts:
    rep('static inline uint32_t hashPair', '''// Tree and reducer IDs are narrow sequential integers. Structural
// signatures use the separate full-width mix below.
static inline uint32_t internHash(uint32_t a,uint32_t b) {
    return uint32_t(((uint64_t(a)<<32 | b)*0xd6e8feb86659fd93ULL)>>32);
}
static inline uint32_t hashPair''')
    rep('unsigned p = hashPair(a, b)', 'unsigned p = internHash(a, b)')
    rep('unsigned slot = hashPair(v.l, v.r)', 'unsigned slot = internHash(v.l, v.r)')
    rep('Syntax() : table(1 << 22)', 'Syntax() : table(1 << 19)')
    rep('        if (int(tree.size()) >= maxTrees) return -1;', '''        if (int(tree.size()) >= maxTrees) return -1;
        if (tree.size()*3 >= table.size()*2) {
            table.assign(table.size()*2,0);
            for (int i=3;i<int(tree.size());++i) {
                unsigned slot=internHash(tree[i].l,tree[i].r)&(table.size()-1);
                while (table[slot]) slot=(slot+1)&(table.size()-1);
                table[slot]=i;
            }
            p=internHash(a,b)&(table.size()-1);
            while (table[p]) p=(p+1)&(table.size()-1);
        }''')
    rep('''        int reversed[4] = {last}, n = 1;
        while (w >= 2) { reversed[n++] = nodes[w].r; w = nodes[w].l; }
        for (int j = 0; j < n; ++j) args[j] = reversed[n - 1 - j];''','''        // The head of a redex has at most three previously supplied arguments.
        if (w<2) args[0]=last;
        else {
            int x=nodes[w].l, a=nodes[w].r;
            if (x<2) { w=x; args[0]=a; args[1]=last; }
            else {
                int y=nodes[x].l, b=nodes[x].r;
                if (y<2) { w=y; args[0]=b; args[1]=a; args[2]=last; }
                else { w=nodes[y].l; args[0]=nodes[y].r; args[1]=b; args[2]=a; args[3]=last; }
            }
        }''')
    rep('''        int dest = 6;
        for (auto op : rules.ops[w]) {''','''        const auto& ops=rules.ops[w];
        if (ops.empty()) return args[rules.result[w]];
        if (ops.size()==1) return app(args[ops[0].first],args[ops[0].second]);
        int dest = 6;
        for (auto op : ops) {''')
if 'lazy' in opts:
    rep('    int alias = -1;\n};','''    int alias = -1;
    unsigned smallMass() const { return slot>>24; }
};''')
    rep('table[nodes[i].slot] = 0','table[nodes[i].slot & 0xffffffu] = 0')
    rep('uint32_t(4207 + i), 0, 0, 0, 1','uint32_t(4207 + i), 1u<<24, 0, 0, 1')
    rep('    void note(int id, Count cost) {','''    vector<int> measures;
    void measure(int t) {
        if (nodes[t].mass) return;
        measures.clear(); measures.push_back(t);
        while (!measures.empty()) {
            auto& u=nodes[measures.back()];
            auto& a=nodes[u.l];
            auto& b=nodes[u.r];
            if (!a.mass) { measures.push_back(u.l); continue; }
            if (!b.mass) { measures.push_back(u.r); continue; }
            u.shape=hashPair(a.shape,b.shape);
            u.mass=plusCount(a.mass,b.mass);
            measures.pop_back();
        }
    }
    void note(int id, Count cost) {''')
    rep('min(Count(nodes[l].aliasSize),nodes[l].mass)','min(unsigned(nodes[l].aliasSize),nodes[l].smallMass())')
    rep('min(Count(nodes[r].aliasSize),nodes[r].mass)','min(unsigned(nodes[r].aliasSize),nodes[r].smallMass())')
    rep('u.aliasSize <= u.mass || u.mass > Count(budget)','u.aliasSize <= u.smallMass() || u.smallMass() > unsigned(budget)')
    if 'light.slow' in base:
        rep('hashPair(l.shape, r.shape), p, 0, 0, plusCount(l.mass, r.mass)', 'hashPair(l.shape,r.shape), p | (min(255u,l.smallMass()+r.smallMass())<<24), 0, 0, 0')
        rep('            u.shape=hashPair(a.shape,b.shape);','            // Shape is also used for cross-arena cutoff hints.')
    else:
        rep('hashPair(l.shape, r.shape), p, 0, 0, plusCount(l.mass, r.mass)', '0, p | (min(255u,l.smallMass()+r.smallMass())<<24), 0, 0, 0')
        rep('                uint32_t sig = raw.wh','                e.measure(raw.wh>=0 ? raw.wh : root);\n                uint32_t sig = raw.wh')
    rep('        auto& nf = e.nodes[u.nf];', '        e.measure(u.nf);\n        auto& nf = e.nodes[u.nf];')
    rep('                    const auto& x = symbolic.nodes', '                    symbolic.measure(symbolic.nodes[w].nf);\n                    const auto& x = symbolic.nodes')
    rep('        const auto& m = symbolic.metrics[nf];', '        symbolic.measure(nf);\n        const auto& m = symbolic.metrics[nf];')
if 'large' in opts:
    rep('{1100, 4900, 22000, 110000, 1000000}', '{3400, 12000, 48000, 190000, 1000000}')
if 'o3' in opts:
    base='#if defined(__GNUC__) && !defined(__clang__)\n#pragma GCC optimize ("O3")\n#endif\n'+base
(work/('sk_round2_'+name+'.cpp')).write_text(base,encoding='utf8')

