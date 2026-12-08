"""Sample working-set turnover and scan order with uniform replacement."""
from random import Random
from statistics import mean
import sys
from cache_revision_lab import CONFIGS, belady_misses


def trial(cfg,seed,w,laps,pattern,spread):
    c,k,n=cfg
    rng=Random(seed)
    cache=set(range(c)); inv=list(cache)
    prev=list(range(c));park=[];lost=set()
    order=dict(zip(prev,range(c)));cur=c
    tr=prev[:];ms=c
    def query(p):
        nonlocal ms
        if len(tr)>=n:
            order[p]=len(tr)
            return
        tr.append(p);order[p]=len(tr)
        if p in cache:return
        i=rng.randrange(c);cache.remove(inv[i]);inv[i]=inv[-1];inv[-1]=p
        cache.add(p);ms+=1
    while len(tr)<n:
        common=[p for p in prev if p not in lost]
        if pattern=="old":common.sort(key=order.get,reverse=True)
        elif pattern=="new":common.sort(key=order.get)
        else:rng.shuffle(common)
        count=w if park else w+1
        retired=common[:count];core=common[count:];core.sort(key=order.get)
        blocked=set(prev)|set(park); paid=[]
        while len(paid)<count:
            if cur not in blocked:paid.append(cur);blocked.add(cur)
            cur=(cur+1)%k
        pp=park+paid[:not bool(park)]
        paid=paid[0 if park else 1:]
        park=retired if park else retired[1:]
        mid=core[:round(len(core)*spread)];rem=core[len(mid):]
        live=pp[:];lost=set()
        for x in pp:query(x)
        for x in mid:query(x);live.append(x)
        for x in paid:
            u=live.pop();lost.add(u);query(x);live.append(x)
        for x in rem:query(x);live.append(x)
        for _ in range(laps-1):
            live.sort(key=order.get)
            for x in live:query(x)
        prev=live+list(lost)
    opt=belady_misses(tr,c)
    return 100*(1-opt/ms)


if __name__=='__main__':
    cnt=int(sys.argv[1])
    for cfg in CONFIGS:
        c,k,n=cfg;res=[]
        for w in range(1,min(6,max(2,c//5))+1):
            for nloop in [1,2,3,5,9]:
                for pat in ['old','new','shuffle']:
                    for sf in [0,.3,.8]:
                        sc=mean(trial(cfg,seed,w,nloop,pat,sf) for seed in range(7540,7540+cnt))
                        res.append((round(sc,3),w,nloop,pat,sf))
        print(c,sorted(res,reverse=True)[:6],flush=True)
