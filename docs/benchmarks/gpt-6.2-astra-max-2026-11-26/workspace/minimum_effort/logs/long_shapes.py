from verify import *


def generate(seed,length,style):
    rng=random.Random(seed)
    n=8
    T=LIMIT-10000
    hi=850000000
    # Several protected historical records keep vacancies open during the trace.
    hist=[(-hi+i*100,T-i,0) for i in range(4)]
    hist += [(-100-j*50,T-rng.randrange(100),j) for j in range(1,n)]
    ranks=[len(hist)]+[3,4,5,6,7,8,9]
    board=sorted(hist)
    ops=[]
    def add(u,m):
        row=(-m,T+len(ops)+1,u)
        bisect.insort(board,row)
        ops.append(row)
    for j in range(length):
        bad=unmet(board,ranks)
        bad=[u for u,k in bad if u]
        if not bad: break
        u=rng.choice(bad)
        if style==0:
            score=30000+(j+1)*50000
        elif style==1:
            score=30000+(j+1)*50000-rng.randrange(0,min(j+1,12))*50000+rng.randrange(100)
        else:
            score=30000+(j//9)*200000+rng.randrange(190000)
        add(u,score)
    while unmet(board,ranks):
        bad=unmet(board,ranks)
        u=bad[0][0]
        add(u,hi+10000-10*ranks[u])
        if len(ops)>9999:raise RuntimeError("generated trace too long")
    pos={row:i for i,row in enumerate(board)}
    return encode(ranks,hist,[(r[2],pos[r]) for r in ops])


if __name__=="__main__":
    for length in (50,600,4800):
        for style in range(3):
            name=f"longshape_{length}_{style}"
            s=generate(557,length,style)
            (LOG/(name+".in")).write_text(s)
            try: print(name,execute(s,tag=name,timeout=2.5),flush=True)
            except subprocess.TimeoutExpired: print(name,"TIMEOUT",flush=True)
