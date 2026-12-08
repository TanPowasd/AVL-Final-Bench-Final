from pathlib import Path
from collections import defaultdict
s=Path('data/samples/specimen_6.in').read_text().split()[1]
raw=list(map(int,s))
width=256;mask=(1<<width)-1
bits=int(s[::-1],2)
for stride in range(1,8):
    for skip in range(min(3,stride)):
        t=raw[skip::stride][:2200]
        st=[0]
        for b in t:st.append(st[-1]+b)
        pairs=[]
        buckets={}
        for i in range(25,2000):
            key=(i%12,tuple(raw[skip+i*stride-3:skip+i*stride+4]))
            if key in buckets:pairs.append((buckets[key],i))
            buckets[key]=i
        for l0 in range(1,13):
            for l1 in range(1,13):
                if l0+l1<=2*stride:continue
                p=[i*l0+(l1-l0)*st[i] for i in range(len(t))]
                survivors=[mask]*3
                for i,j in pairs[:160]:
                    mismatch=(bits>>p[i])^(bits>>p[j])
                    for k,delta in enumerate([mismatch,mismatch^(mismatch<<1),mismatch^(mismatch>>1)]):
                        survivors[k]&=~delta
                    if not any(survivors):break
                if any(survivors):
                    print('candidate',stride,skip,l0,l1,[[(i) for i in range(width) if v>>i&1][:16] for v in survivors],flush=True)
