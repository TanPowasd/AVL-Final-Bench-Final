from pathlib import Path
from collections import Counter, defaultdict
from itertools import groupby
from math import gcd
def load(n):
    return Path(f'data/samples/specimen_{n}.in').read_text().split()[1]
exec(Path('logs/explore.py').read_text().split('for f in sorted')[0])
s=load(1)
for w in [88,89,90]:
    for edge in ['wrap','zero','one']:
        pairs=defaultdict(Counter)
        for i in range(w*800):
            j=i%w
            l=s[i-1] if j else (s[i+w-1] if edge=='wrap' else str(int(edge=='one')))
            r=s[i+1] if j<w-1 else (s[i-w+1] if edge=='wrap' else str(int(edge=='one')))
            pairs[l+s[i]+r][s[i+w]]+=1
        print(w,edge,'rule',sum((c.most_common(1)[0][0]=='1') << int(k,2) for k,c in pairs.items()),sum(c.total()-c.most_common(1)[0][1] for c in pairs.values()))
print('rows1',*[s[i:i+89] for i in range(0,7*89,89)],sep='\n')
s=load(2)
for k in [5,25,125,625,3125]:
    c=Counter(s[i:i+k] for i in range(0,len(s)-k+1,k))
    print('s2',k,len(c),c.most_common(15) if k==5 else [(v,len(key)) for key,v in c.most_common(15)])
s=load(3)
key=s[:16]
ps=[p for p in range(len(s)) if s.startswith(key,p)]
chunks=Counter(s[i:j] for i,j in zip(ps,ps[1:]))
print('s3 return words',len(ps),len(chunks),chunks.most_common(20))
s=load(5)
for t in [0,11040,41400,80040,96002]:
    W=23
    j=t//W*W
    rows=[s[i:i+W] for i in range(j,j+W*32,W)]
    print('s5',j,[(a, (int(a,2)^int(b,2)).bit_count()) for a,b in zip(rows[:24],rows[1:])])
for div in [23,46,230,345,460,690,920,1150,2300]:
    ds=Counter((int(s[i:i+23],2)^int(s[i+div:i+div+23],2)).bit_count() for i in range(0,len(s)-div-22,23))
    print('s5 lag',div,ds)
s=load(6)
r=[len(list(g)) for _,g in groupby(s)]
print('run pairs',Counter(zip(r,r[1:])), Counter(zip(r[::2],r[1::2])))
for k in [1,2,3,4,5,6,8,10]:
    for off in range(k):
        ch=[tuple(r[i:i+k]) for i in range(off,len(r)-k,k)]
        if off<3:print('run blocks',k,off,len(set(ch)),Counter(ch).most_common(5))
for f in [4,7,8]:
    s=load(f)
    print('randomlike',f)
    for n in [12,14,16,18,20,24,32,48,64]:
        ct=Counter(s[i:i+n] for i in range(len(s)-n+1))
        print(n,len(ct),max(ct.values()),sum(x*(x-1)//2 for x in ct.values()),end=' / ')
    print()
    for n in [2,3,4,5,7,8,11,16,24,31,32,48,64,128]:
        short=[]
        for j in range(n):
            deg,pol=bm(s[j::n][:384])
            if deg<154: short.append((j,deg))
        if short: print('decimated bm',n,short[:30])
