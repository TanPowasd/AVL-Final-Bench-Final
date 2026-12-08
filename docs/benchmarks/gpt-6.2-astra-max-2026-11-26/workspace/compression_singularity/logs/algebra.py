from pathlib import Path
from itertools import combinations
from collections import Counter

def fit(s, d, degree, start=0):
    n=1+sum(__import__('math').comb(d,i) for i in range(1,degree+1))+70
    if start+d+n>len(s):
        return
    cols=[int(s[start+d-i:start+d-i+n],2) for i in range(1,d+1)]
    want=int(s[start+d:start+d+n],2)
    feats=[()] + [v for k in range(1,degree+1) for v in combinations(range(d),k)]
    basis={}
    for i,f in enumerate(feats):
        v=(1<<n)-1
        for t in f:v &= cols[t]
        u=1<<i
        while v:
            j=v.bit_length()
            if j not in basis:
                basis[j]=v,u
                break
            w,z=basis[j]
            v ^= w
            u ^= z
    sel=0
    while want:
        pair=basis.get(want.bit_length())
        if not pair:return
        want^=pair[0];sel^=pair[1]
    return [tuple(i+1 for i in f) for j,f in enumerate(feats) if sel>>j&1]

for fam in [4,8,5,6]:
    s=Path(f'data/samples/specimen_{fam}.in').read_text().split()[1]
    print(fam,flush=True)
    for d in range(17,28):
        c=Counter(s[i:i+d] for i in range(len(s)-d))
        print(d,len(c),max(c.values()),end=' / ')
    print()
    for d,k in [(24,2),(40,2),(64,2),(19,3),(24,3),(30,3)]:
        z=fit(s,d,k)
        print('polynomial',d,k,len(z) if z else z,z[:30] if z else '',flush=True)
