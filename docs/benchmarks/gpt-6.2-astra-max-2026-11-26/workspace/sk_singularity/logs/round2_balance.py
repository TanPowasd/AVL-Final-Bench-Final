from pathlib import Path
work=Path('agents/submissions')
p=(work/'sk_round2_unary.cpp').read_text(encoding='utf8')
old='''        else {
            n=maxLeaves;
            evaluate(id,level+1);
            n=activeSize;
        }'''
assert p.count(old)==1
p=p.replace(old,'''        else {
            if (broadRules) n=maxLeaves;
            evaluate(id,level+1);
            n=activeSize;
        }''')
(work/'sk_round2_balanced.cpp').write_text(p,encoding='utf8')

