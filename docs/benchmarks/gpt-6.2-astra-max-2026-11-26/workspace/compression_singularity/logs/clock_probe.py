from pathlib import Path
from collections import Counter
exec(Path('logs/explore.py').read_text().split('for f in sorted')[0])
def solve(rows,vals,n):
    basis={}
    for a,b in zip(rows,vals):
        while a:
            i=a.bit_length()-1
            if i not in basis:
                basis[i]=a,b
                break
            w,z=basis[i];a^=w;b^=z
        if not a and b:return
    r=0
    for i,(w,z) in sorted(basis.items()):
        r|=(z^(w&r).bit_count()%2)<<i
    return r
s=Path('data/samples/specimen_8.in').read_text().split()[1]
period=1023;d=25
def polyrem(a,b):
    while a.bit_length()>=b.bit_length():a^=b<<(a.bit_length()-b.bit_length())
    return a
cs=[s[j::period] for j in range(period)]
pol=sum(1<<(d-i) for i in bm(cs[0])[1])
print('factors',hex(pol),[(hex(i),i.bit_length()-1) for i in range(3,1<<(d//2+1),2) if polyrem(pol,i)==0])
for step in [1,2,3,4,7,23]:
    tr=[]
    for j,v in enumerate(cs):
        b=cs[(j+step)%period][(j+step)//period:]
        rows=[int(v[i:i+d][::-1],2) for i in range(2*d)]
        tr.append(solve(rows,map(int,b),d))
    c=Counter(tr)
    print(step,len(c),c.most_common(12))
    if len(c)<=4:
        print('control',[(v,bm(''.join('1' if z==v else '0' for z in tr))) for v in c])
