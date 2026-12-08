import math
import sys
from itertools import combinations


def prime(p):
    a,b=p
    r=max(abs(a),abs(b))
    n=a*a-a*b+b*b
    if not a or not b or a==b:
        if r%3!=2: return False
        n=r
    return n>=2 and all(n%d for d in range(2,math.isqrt(n)+1))


two=((2,1),(-2,-1),(1,2),(-1,-2),(1,-1),(-1,1))
def adjacent(p):
    a,b=p
    s=1 if (a+b)%3==1 else -1
    return [(a+s,b),(a,b+s),(a-s,b-s)]


def solve(radius,rules):
    points={(1,0)}
    for _ in range(radius):
        points.update({q for p in points for q in adjacent(p)})
    cells={v:i+1 for i,v in enumerate(sorted(p for p in points if prime(p)))}
    constraints=set()
    bans={}
    for p,i in cells.items():
        for q in adjacent(p)+[(p[0]+a,p[1]+b) for a,b in two]:
            if q not in cells:continue
            constraints.add(tuple(sorted((i,cells[q]))))
        for a,b in two[::2]:
            q=(p[0]+a,p[1]+b)
            r=(q[0]+a,q[1]+b)
            if q in cells and r in cells: constraints.add(tuple(sorted((-i,-cells[q],-cells[r]))))
    for i,j in combinations(cells,2):
        a,b=j[0]-i[0],j[1]-i[1]
        if (a,b) in two:
            holes=[(i[0]-a,i[1]-b),(j[0]+a,j[1]+b)]
        elif a%2==0 and b%2==0 and (a//2,b//2) in two:
            holes=[(i[0]+a//2,i[1]+b//2)]
        else: continue
        for h in holes: bans.setdefault(h,set()).add((-cells[i],-cells[j]))
    if rules:
        for p,pairs in bans.items():
            x,y=p
            for q in adjacent(p)+([(x+a,y+b) for a,b in two if prime((x+a,y+b))] if prime(p) else []):
                if q>p and q in bans:
                    for i in pairs:
                        for j in bans[q]:
                            constraints.add(tuple(sorted(set(i+j))))
    clauses=sorted(constraints,key=len)
    def search(data,assigned):
        while True:
            units={c[0] for c in data if len(c)==1}
            if not data: return assigned
            if () in data or any(-x in units for x in units): return None
            if units:
                assigned=assigned|units
                data=[tuple(i for i in c if -i not in units) for c in data if not units.intersection(c)]
            else: break
        c=min(data,key=len)
        v=max(c,key=lambda i: sum(i in d for d in data))
        for i in (v,-v):
            sol=search([(i,)]+data,assigned)
            if sol is not None: return sol
        return None
    sol=search(clauses,set())
    print(radius,rules,len(cells),len(clauses),'SAT' if sol is not None else 'UNSAT',flush=True)
    if sol is not None:return sorted(v for v,k in cells.items() if k in sol)

if __name__=='__main__':
    for r in map(int,sys.argv[1:]):
        for k in (0,1): solve(r,k)
