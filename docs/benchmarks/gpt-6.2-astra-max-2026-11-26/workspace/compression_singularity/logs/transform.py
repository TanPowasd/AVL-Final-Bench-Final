from pathlib import Path
from collections import defaultdict,Counter
from itertools import product

s=Path('data/samples/specimen_5.in').read_text().split()[1]
for phase in [1,-1]:
    w0=23
    motif=[int(s[j:280:w0].count('1')*2>len(s[j:280:w0])) for j in range(w0)]
    u=[int(c) ^ motif[i%w0] for i,c in enumerate(s)]
    inv=''.join(map(str,u))
    print('demask',inv[:1000:8],flush=True)
    for w in [351,352,353,354,355]:
        for radius in [1,2]:
            counts=defaultdict(Counter)
            for j in range(2000,20000):
                counts[inv[j-radius:j+radius+1]][inv[j+w]]+=1
            if phase==1:print(w,radius,sum(min(c.values()) for c in counts.values() if len(c)>1))
    break
for fam in [2,3,6]:
    s=Path(f'data/samples/specimen_{fam}.in').read_text().split()[1]
    solutions=set()
    for start in [100,777,2024]:
        for off in range(18):
            x=s[start+off:start+off+2000]
            for a in range(1,22):
                u=x[:a]
                pos=0
                while x.startswith(u,pos):pos+=a
                for b in range(1,22):
                    for i in range(pos%a,pos+1,a):
                        v=x[i:i+b]
                        if v==u:continue
                        # Greedy both ways. Recheck candidates with longer suffixes.
                        for pair in [(u,v),(v,u)]:
                            j=0
                            while j<1990:
                                if x.startswith(pair[0],j):j+=len(pair[0])
                                elif x.startswith(pair[1],j):j+=len(pair[1])
                                else:break
                            if j>=1990 and (len(u)>1 or len(v)>1):
                                solutions.add(tuple(sorted(pair)))
    print(fam,'2-word dictionaries',sorted(solutions,key=lambda x:sum(map(len,x)))[:24],flush=True)
