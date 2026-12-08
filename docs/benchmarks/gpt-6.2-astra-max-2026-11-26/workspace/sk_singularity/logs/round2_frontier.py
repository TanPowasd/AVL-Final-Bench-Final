from pathlib import Path
folder=Path('agents/submissions')
p=(folder/'sk_round2_lift.cpp').read_text(encoding='utf8')
def sub(a,b):
    global p
    assert p.count(a)==1,a
    p=p.replace(a,b)
sub('    int arity[2], result[2], copies[2]{}, occurrences[2][4]{};', '''    int arity[2], result[2], copies[2]{}, occurrences[2][4]{};
    bool usesBothTails() const {
        return occurrences[0][arity[0]-1] && occurrences[1][arity[1]-1];
    }''')
sub('    bool broadRules, expensiveRecord=false;', '    bool broadRules, bothTails, expensiveRecord=false;')
sub('        broadRules=high>=4 || (2*high+low)*freeLeaves>128;', '''        // When both heads retain their last argument, supplying a tail can
        // expose previously suspended computations. Explore these with a
        // fresh cutoff table and protect their deeper verification queue.
        bothTails=rule.usesBothTails();
        broadRules=!bothTails && (high>=4 || (2*high+low)*freeLeaves>128);''')
sub('            if (broadRules || req>=0) n=maxLeaves;', '            if (broadRules || (req>=0 && !bothTails)) n=maxLeaves;')
sub('broadRules ? 24000 : expensiveRecord ? 37500 : 33500','broadRules ? 24000 : bothTails ? 38500 : expensiveRecord ? 37500 : 33500')
sub('    if (freeLeaves>=21 && projection && max(rule.ops[0].size(),rule.ops[1].size())<=3)', '    if (freeLeaves>=21 && projection && !rule.usesBothTails() && max(rule.ops[0].size(),rule.ops[1].size())<=3)')
(folder/'sk_round2_frontier.cpp').write_text(p,encoding='utf8')

