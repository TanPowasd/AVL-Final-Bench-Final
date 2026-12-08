from pathlib import Path
from collections import Counter
from itertools import combinations
for fam in [4,5,6,8]:
    s=Path(f'data/samples/specimen_{fam}.in').read_text().split()[1]
    for d in ([21,22,23] if fam==4 else [16,24]):
        mask=(1<<(d-1))-1
        for xor in [True,False]:
            tab={}
            st=int(s[:d],2)
            mis=0;seen=0
            for i in range(d,len(s)):
                v=(s[i]=='1') ^ ((st>>(d-1)) if xor else 0)
                key=st & mask
                if key in tab:
                    seen+=1
                    mis+=tab[key]!=v
                tab[key]=v
                st=key*2+(s[i]=='1')
            dif=[sum(v!=tab[k ^ (1<<j)] for k,v in tab.items() if k ^ (1<<j) in tab)/max(1,sum(k ^ (1<<j) in tab for k in tab)) for j in range(d-1)]
            print(fam,d,xor,'mismatch',mis,seen,'influence',[round(v,3) for v in dif],flush=True)
    if fam==6:
        for k in [4,5,8,14,21,30]:
            print(k, Counter(s[i:i+k] for i in range(500,len(s)-k)).most_common(12))
