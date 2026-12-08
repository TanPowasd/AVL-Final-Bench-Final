from pathlib import Path
base=Path('agents/submissions')
p=(base/'sk_round2_patience.cpp').read_text(encoding='utf8')
p=p.replace('usesBothTails','needsDeepFrontier').replace('bothTails','deepFrontier')
old='return occurrences[0][arity[0]-1] && occurrences[1][arity[1]-1];'
p=p.replace(old,'''return max(ops[0].size(),ops[1].size())>=4 &&
               occurrences[0][arity[0]-1] && occurrences[1][arity[1]-1];''')
p=p.replace('        // When both heads retain their last argument, supplying a tail can','        // With a branching rewrite and both heads retaining the last argument, a tail can')
p=p.replace(' && !rule.needsDeepFrontier() && max(rule.ops[0].size(),rule.ops[1].size())<=3',' && max(rule.ops[0].size(),rule.ops[1].size())<=3')
p=p.replace('broadRules ? 24000 : deepFrontier ? 38500 : expensiveRecord ? 37500 : 33500','broadRules ? 24000 : expensiveRecord ? 37500 : 33500')
(base/'sk_round2_finalist.cpp').write_text(p,encoding='utf8')

