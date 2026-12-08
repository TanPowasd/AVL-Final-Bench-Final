from pathlib import Path
work=Path('agents/submissions')
p=(work/'sk_round2_steady.cpp').read_text(encoding='utf8')
def sub(a,b):
    global p
    assert p.count(a)==1,a
    p=p.replace(a,b)
sub('    bool beganAnchors=false;', '    bool beganAnchors=false;\n    int targetLeaves=0;')
sub('        beganAnchors=true;\n        n=maxLeaves; end=stop;', '''        beganAnchors=true;
        int warmLeaves=maxLeaves;
        if (targetLeaves) maxLeaves=targetLeaves;
        n=maxLeaves; end=stop;''')
sub('        deferred.clear();\n        seedAnchors();', '''        deferred.clear();
        if (n>warmLeaves && solved && live()) {
            // Lift the shorter record through the repeated contexts already in
            // its syntax before using the longer budget for fresh exploration.
            int foundation=best;
            extrapolate(foundation);
            if (live()) expand(foundation);
        }
        seedAnchors();''')
sub('''        if (broadRules && n>8) {
            end=begin+(end-begin)*80/100;''', '''        if ((broadRules || targetLeaves>n) && n>8) {
            end=begin+(end-begin)*(targetLeaves>n ? 70 : 80)/100;''')
sub('        if (int(s.tree.size())>Syntax::maxTrees-45000) compact();','        if (int(s.tree.size())>Syntax::maxTrees-45000) compact();')
sub('    Search search(n,vmax,syntax,rule,start,end);','''    int freeLeaves=n-(syntax.requirement<0 ? 0 : syntax.tree[syntax.requirement].size-1);
    int warmLeaves=n;
    bool projection=rule.result[0]<4 || rule.result[1]<4;
    if (freeLeaves>=21 && projection && max(rule.ops[0].size(),rule.ops[1].size())<=3)
        warmLeaves=n-n/6;
    Search search(warmLeaves,vmax,syntax,rule,start,end);
    search.targetLeaves=n;''')
sub('            if (broadRules) n=maxLeaves;', '            if (broadRules || req>=0) n=maxLeaves;')
sub('    struct Branch { int side; bool left; };', '''    // A path keeps the mandatory subtree (or a chosen atom) intact. Each
    // branch places another subtree on the left or the right of that path.
    struct Branch { int side; bool left; };''')
sub('    void learnCaps(int t) {','''    // Extract outer contexts that turn modest pieces into expensive complete
    // programs. They also test pieces that are poor when run by themselves.
    void learnCaps(int t) {''')
(work/'sk_round2_lift.cpp').write_text(p,encoding='utf8')

