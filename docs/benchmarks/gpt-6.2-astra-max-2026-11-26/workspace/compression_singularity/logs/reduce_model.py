from pathlib import Path
exec(Path('logs/word_fit.py').read_text().split('examples=')[0])
def ends(a,b,start=True):
    return (a.startswith(b) if start else a.endswith(b))
def factor(d):
    leaves=list(d)
    while True:
        best=None
        for i,(u,v) in enumerate(leaves):
            for j,(p,q) in enumerate(leaves):
                if i==j or len(p)>=len(u) or len(q)>=len(v):continue
                for frontend in [True,False]:
                    if ends(u,p,frontend) and ends(v,q,frontend):
                        uu,vv=(u[len(p):],v[len(q):]) if frontend else (u[:-len(p)],v[:-len(q)])
                        score=len(q)*5+len(p)
                        if (uu,vv) in leaves:score+=70
                        if best is None or score>best[0]:best=(score,i,(uu,vv))
        if not best: return leaves
        _,i,new=best
        if new in leaves:leaves.pop(i)
        else:leaves[i]=new
best=1e9
for rot in range(-10,11):
    for r2 in range(-5,6):
        pp=[(u[rot:]+u[:rot],v[r2:]+v[:r2]) for u,v in zip(leaf,F)]
        res=factor(pp)
        score=sum(len(v)*4+len(u) for u,v in res)
        if score<best:print('factored',rot,r2,len(res),score,[(len(u),len(v)) for u,v in res],flush=True);best=score
def comp(leaf,F):
    known=[None]*len(leaf)
    rules=sorted(zip(F,leaf),key=lambda q:(len(q[0]),len(q[1])))
    def solve(i,z,pos):
        if i==len(rules):return [x if x is not None else b'' for x in known]
        sy,word=rules[i]
        if z==len(sy):return solve(i+1,0,0) if pos==len(word) else None
        j=sy[z]
        if known[j] is not None:
            return solve(i,z+1,pos+len(known[j])) if word.startswith(known[j],pos) else None
        for k in range(min(10,len(word)-pos)+1):
            known[j]=word[pos:pos+k]
            r=solve(i,z+1,pos+k)
            if r:return r
        known[j]=None
    return solve(0,0,0)
for x in range(-4,5):
    for y in range(-3,4):
        res=comp([u[x:]+u[:x] for u in leaf],[v[y:]+v[:y] for v in F])
        if res:print('desub',x,y,[list(x) for x in res])
