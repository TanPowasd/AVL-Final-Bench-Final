import random
from pathlib import Path
from verify import encode, execute, LIMIT, MOD


def run():
    # The middle record in each disjoint group is penalized in both directions.
    # Evaluate each two-term optimum directly, retaining historical time shifts.
    groups = 1900
    hist, ranks, ops = [], [], []
    T = LIMIT-10000
    rng = random.Random(226)
    expected = 0
    for k in range(groups):
        u=3*k
        low=900000000-400000*k
        high=low+150000+rng.randrange(80000)
        t1,t2,t3 = T-rng.randrange(1000),T-rng.randrange(1000),T-rng.randrange(2000)
        mid_t=T-rng.randrange(60000)
        hist += [(-high-70000,t3,u+2),(-high,mid_t,u+2),(-low-5,T-1,u+2),
                 (-low-3,t2,u+1),(-low-2,t1,u)]
        ranks.extend([8*k+2,8*k+3,8*k+1])
        ops.extend([(u,8*k+4),(u+1,8*k+2),(u,8*k+1)])
        e0=high-low-2+abs(mid_t-t1)
        t=T+3*k+1
        # New middle score x lies in [low+6,high]. Terms are 2^(x+A) and 2^(B-x).
        A=t-t2-low-3
        B=high+2
        x=max(low+6,min(high,(B-A)//2))
        expected=(expected+pow(2,e0,MOD)+pow(2,x+A,MOD)+pow(2,B-x,MOD))%MOD
    for k in range(200000-len(hist)):
        hist.append((-1,T-k,k%(3*groups)))
    rng.shuffle(hist)
    case=encode(ranks,hist,ops)
    Path("logs/fixed_200k.in").write_text(case,encoding="ascii")
    Path("logs/fixed_200k.out").write_text(str(expected)+"\n",encoding="ascii")
    print("independent groups",execute(case,expected,"fixed_200k"),flush=True)
    # 9,999 intermediate improvements below the top score and a final win.
    L=10000
    top=800000000
    hist=[(-top,T,0),(-10,T-1,1)]
    ranks=[2,1]
    ops=[(1,L-j) for j in range(L-1)]+[(1,0)]
    expected=pow(2,top-10+1,MOD)
    for j in range(1,L):
        # Strictly increasing intermediate scores ending at the historical top (tie).
        expected += pow(2,L-1-j+j,MOD)
    case=encode(ranks,hist,ops)
    Path("logs/fixed_10k.in").write_text(case,encoding="ascii")
    Path("logs/fixed_10k.out").write_text(str(expected%MOD)+"\n",encoding="ascii")
    print("long trace",execute(case,expected,"fixed_10k"),flush=True)


if __name__=="__main__": run()
