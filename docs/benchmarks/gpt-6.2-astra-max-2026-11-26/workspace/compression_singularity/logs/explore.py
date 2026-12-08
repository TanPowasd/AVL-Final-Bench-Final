from pathlib import Path
from collections import Counter
from itertools import groupby
from math import log2

def bm(s):
    c = b = 1
    deg, last, window = 0, -1, 0
    for n, x in enumerate(s):
        window = (window << 1) | (x == '1')
        if (c & window).bit_count() % 2:
            old = c
            c ^= b << (n-last)
            if 2*deg <= n:
                deg = n+1-deg
                b, last = old, n
    return deg, [i for i in range(deg+1) if c >> i & 1] if deg < 151 else c.bit_count()

def ent(c):
    n = c.total()
    return sum(x/n*log2(n/x) for x in c.values())

for f in sorted(Path('data/samples').glob('specimen*.in')):
    s = f.read_text().split()[1]
    b = int(s[:24000], 2)
    mask = (1<<14000)-1
    print('\n',f.name)
    print('acf',sorted([(abs(v-7000), d, v) for d in range(1,3400) for v in [((b^b>>d)&mask).bit_count()]],reverse=True)[:15])
    print('bm',bm(s[:2048]), bm(s[6219:8267]))
    print('block variability', [(w,len(set(s[i:i+w] for i in range(0,16000,w))),round(ent(Counter(s[i:i+w] for i in range(0,16000,w))),2)) for w in range(2,25)])
    print('factor complexity',[(k,len(set(s[i:i+k] for i in range(6000)))) for k in [6,10,16,24,48,96,192]])
    print('windows',[(i,s[i:i+58],round(s.count('1',i,i+200)/200,2)) for i in [0,100,200,500,1000,5000,10000,50000,99500]])
    for n in [16,32,64,100]:
        print('repeat', n,[(p, s[:p][:65]) for p in [s.find(s[:n],n)]])
    print('runs',''.join(str(len(list(g)))+',' for _,g in groupby(s[:135])))
