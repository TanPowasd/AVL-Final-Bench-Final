from verify import *


def oracle(ranks,hist,H):
    smallest=-max(hist)[0]
    T=LIMIT-H
    bound=None
    nodes=0
    def go(board,t,total):
        nonlocal bound,nodes
        nodes+=1
        if nodes>60000:raise OverflowError
        if bound is not None and total>=bound: return
        bad=unmet(board,ranks)
        if not bad:
            bound=total; return
        if len(bad)>LIMIT-t: return
        for u,i in bad:
            pt=board[ranks[u]-1]
            paid=total+cost(board[i],pt)
            if bound is not None and paid>=bound: continue
            for m in range(LIMIT,smallest-1,-1):
                # No future record can outrank this owner's best after a score
                # of LIMIT. This is only an impossibility filter for the oracle.
                if board[i][0]==-LIMIT: continue
                row=(-m,t+1,u)
                k=bisect.bisect_left(board,row)
                go(board[:k]+[row]+board[k:],t+1,paid)
    go(sorted(hist),T,0)
    return bound


def deep(seed,count):
    rng=random.Random(seed)
    passed=0
    Hs={}
    while passed<count:
        H=rng.randint(5,10)
        n=rng.randint(2,5)
        M=rng.randint(n,n+3)
        width=rng.randint(2,4)
        T=LIMIT-H
        times=[T,T-1,T-2,T-3,T-6,T-300,T-1800]
        pairs=rng.sample(list(itertools.product(range(LIMIT-width,LIMIT+1),times)),M)
        if all(t!=T for _,t in pairs): continue
        owners=list(range(n))+rng.choices(range(n),k=M-n)
        rng.shuffle(owners)
        hist=[(-m,t,u) for (m,t),u in zip(pairs,owners)]
        ranks=rng.choices(range(1,M+1),k=n)
        if not unmet(sorted(hist),ranks): continue
        # Distinct owners must fit within their respective deadlines.
        if any(x<j for j,x in enumerate(sorted(ranks),1)):continue
        # Immutable histories at the maximum give a cheap infeasibility test.
        immutable=[u for m,_,u in sorted(hist) if -m==LIMIT]
        if any(r<=len(immutable) and u not in immutable[:r] for u,r in enumerate(ranks)):continue
        try:expected=oracle(ranks,hist,H)
        except OverflowError:continue
        if expected is None:continue
        execute(encode(ranks,hist),expected,f"deep_{seed}_{passed}")
        passed+=1
        Hs[H]=Hs.get(H,0)+1
    print("matched deep general",seed,passed,Hs,flush=True)


def mixed(seed,count):
    rng=random.Random(seed)
    timings=[]
    for it in range(count):
        n=rng.choice([15,32,80,400,1024])
        M=min(30000,n*rng.choice([3,7,25,44]))
        H=10
        T=LIMIT-H
        N=rng.randint(3,10)
        scores=[]
        m=rng.choice([999995000,800000000])
        for i in range(M):
            m-=rng.choice([0,0,1,2,4,7,11,13,15,16,300,12000])
            scores.append(m)
        # Random non-contiguous deadlines and owners clustered near a cutoff.
        owners=list(range(n))*((M+n-1)//n)
        hist=[(-s,T-rng.choice([i%37,12,0,7,35,55,100000000])+0,i%n)
              for i,s in enumerate(scores)]
        # Unique (score,time) pairs even at ties.
        start=0
        for i in range(M):
            if not i or scores[i]!=scores[i-1]: start=i
            hi,t,u=hist[i];hist[i]=(hi,t*1 if i==start else T-1000000-i,u)
        hist[0]=(hist[0][0],T,0)
        ranks=[M]*n
        spread=it%5
        if spread==0:
            D=sorted(rng.sample(range(1, max(N+1,n//2+2)),N))
        elif spread==1: D=[N]*N
        elif spread==2: D=[i+1+rng.randint(0,5) for i in range(N)]
        elif spread==3: D=sorted(rng.choices(range(10,20),k=N))
        else: D=[i+1 for i in range(N)]
        us=rng.sample(range(n//2,n),min(N,n-n//2))
        for i,u in enumerate(us):ranks[u]=D[i]
        case=encode(ranks,hist)
        name=f"mixed_{seed}_{it}"
        try:
            elapsed,val=execute(case,tag=name,timeout=2.5)
            timings.append((round(elapsed,1),name,val))
            if elapsed>500:(LOG/(name+".in")).write_text(case,encoding="ascii")
        except subprocess.TimeoutExpired: timings.append((2500,name,None))
    print("mixed stress",seed,count,"maxima",sorted(timings,reverse=True)[:10],
          "over two seconds",sum(t>2000 for t,_,_ in timings),flush=True)


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--seed",type=int,default=71)
    p.add_argument("--count",type=int,default=120)
    p.add_argument("--mixed",action="store_true")
    a=p.parse_args()
    if a.mixed:mixed(a.seed,a.count)
    else:deep(a.seed,a.count)
