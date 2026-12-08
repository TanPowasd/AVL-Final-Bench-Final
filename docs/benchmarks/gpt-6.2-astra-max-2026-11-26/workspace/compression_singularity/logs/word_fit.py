from pathlib import Path
exec(Path('logs/morph_probe.py').read_text().split('s=bytes(map')[0])
s=bytes(map(int,Path('data/samples/specimen_3.in').read_text().split()[1]))
def model():
    for w in markers(s,[1,2,3,4,5]):
        a=split(s[:40000],w)
        if a is None:continue
        q,leaf,pp=a
        global signatures
        signatures={}
        for j in range(min(len(q)-30,3200)):
            k=canon(q[j:j+30]);vals=signatures.setdefault(k,[])
            if len(vals)<30:vals.append(j)
        for j in range(len(leaf)):
            res=split(q,bytes([j]))
            if not res or not 2<len(q)/len(res[0])<5.5:continue
            top,rules,_=res
            m=mappings(q,top)
            if m:
                F=[b'']*len(leaf)
                for i,b in enumerate(rules):F[m[i]]=b
                return leaf,F

leaf,F=model()
examples=[(a,b''.join(leaf[j] for j in children)) for a,children in zip(leaf,F)]
print('examples',[(a.hex(),len(b)) for a,b in examples],flush=True)
def attempt(pairs,k,lo,hi,budget):
    pairs=sorted(pairs,key=lambda t:(len(t[0]),len(t[1])))
    ds=[[],[]];iters=0
    def visit(z,i,j,n):
        nonlocal iters
        iters+=1
        if iters>budget:return
        if z==len(pairs):return [x[:] for x in ds]
        a,b=pairs[z]
        if i==len(a):
            if j==len(b):return visit(z+1,0,0,n)
            return
        b0=a[i];rem=len(a)-i-1
        small=max(lo,len(b)-j-rem*hi);large=min(hi,len(b)-j-rem*lo)
        for v in ds[b0]:
            if small<=len(v)<=large and b.startswith(v,j):
                r=visit(z,i+1,j+len(v),n)
                if r:return r
        if n==k:return
        for length in range(small,large+1):
            v=b[j:j+length]
            if v in ds[b0]:continue
            ds[b0].append(v)
            r=visit(z,i+1,j+length,n+1)
            if r:return r
            ds[b0].pop()
    r=visit(0,0,0,0)
    return r,iters
for delta in [0,1,-1,2,-2,3,-3,4,-4,5,-5,6,-6]:
    group=[(a,b[delta:]+b[:delta]) for a,b in examples]
    for k in [4,5,6,7]:
        r,i=attempt(group,k,2,6,220000)
        if r:
            print('solution',delta,k,r,i,flush=True)
            sys.exit(0)
print('none')
