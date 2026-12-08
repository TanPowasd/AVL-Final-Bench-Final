from pathlib import Path
from itertools import groupby
from collections import Counter
def two_words(s):
    solutions=set()
    for off in range(18):
        x=s[777+off:777+off+800]
        for a in range(1,18):
            u=x[:a]
            pos=0
            while x.startswith(u,pos):pos+=a
            for b in range(1,18):
                for i in range(pos%a,pos+1,a):
                    v=x[i:i+b]
                    if v==u or max(a,b)<=1:continue
                    for pair in [(u,v),(v,u)]:
                        j=0
                        while j<760:
                            if x.startswith(pair[0],j):j+=len(pair[0])
                            elif x.startswith(pair[1],j):j+=len(pair[1])
                            else:break
                        if j>=760:solutions.add(tuple(sorted(pair)))
    return sorted(solutions,key=lambda x:sum(map(len,x)))[:3]
s=Path('data/samples/specimen_6.in').read_text().split()[1]
r=''.join(str(len(list(g))) for _,g in groupby(s))
for name,q in [('runs',r),('d1', ''.join(str(int(a)^int(b)) for a,b in zip(s,s[1:]))),('d2',''.join(str(int(a)^int(b)) for a,b in zip(s,s[2:]))),('runDelta',''.join(str((int(a)-int(b))%4) for a,b in zip(r,r[1:])))]:
    print(name,two_words(q),flush=True)
for fam in [4,5,6,8]:
    s=Path(f'data/samples/specimen_{fam}.in').read_text().split()[1]
    tr=str.maketrans('01','10')
    for k in range(2,50):
        for j in range(min(k,15)):
            x=s[j::k]
            if len(x)<100:continue
            for off in [50,len(x)//2,len(x)-62]:
                w=x[off:off+60]
                for q in [w,w.translate(tr),w[::-1],w[::-1].translate(tr)]:
                    ii=s.find(q)
                    if ii>=0:print('decimation',fam,k,j,off,ii,flush=True);break
