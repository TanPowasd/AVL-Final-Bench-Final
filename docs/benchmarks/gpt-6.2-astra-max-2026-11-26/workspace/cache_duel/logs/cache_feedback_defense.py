"""Test control policies on request streams whose future depends on a real miss."""
from cache_revision_lab import *
from cache_cross_revision import game

base=module("new")


class Defender(base.Defender):
    arms=("ensemble","mru","round","stack","mark","frequency")
    armlen=18
    warm=4
    cap=100000
    def __init__(self,c,k,n,seed):
        super().__init__(c,k,n,seed)
        self.rate=[[2.,4.],[2.,4.]]
        self.prev_hit=None
        self.opt=base.PrefixOpt(c,k)
        self.faults=0
        self.clock=0
        self.selected=-1
        self.visits = [0]*len(self.arms)
        self.utilities = [[] for _ in self.arms]
        self.order=Random(seed+195).sample(range(len(self.arms)),len(self.arms))
        self.live=False
        self.budget=n
        self.switches=0

    def step(self,t,key,hit,need):
        c=self.c
        self.opt.add(t,key)
        self.faults+=not hit
        if self.prev_hit is not None:
            r=self.rate[self.prev_hit]
            r[0]=.994*r[0]+(t-self.last[key]<=max(3,c//4) and self.last[key]>=0)
            r[1]=.994*r[1]+1
        self.prev_hit=hit
        ev=super().step(t,key,hit,need)
        diff=self.rate[0][0]/self.rate[0][1]-self.rate[1][0]/self.rate[1][1]
        if (not self.live and c<=self.cap and t>8*c and self.opt.misses<.68*self.faults
                and diff>.18):
            self.live=True
        if self.live:
            if self.clock>=self.armlen*c:
                do=self.opt.misses-self.start_opt
                dm=self.faults-self.start_real
                self.utilities[self.selected].append((do,dm))
                self.visits[self.selected]+=1
                self.clock=0
            if self.clock==0:
                def value(i):
                    runs=self.utilities[i]
                    if not runs:
                        return 100
                    o=sum(x for x,y in runs[-4:])
                    m=sum(y for x,y in runs[-4:])
                    return (o+3)/(m+7)+.05/(len(runs)**.5)
                chosen=max(self.order,key=value)
                self.switches+=chosen!=self.selected
                self.selected=chosen
            if self.clock==self.warm*c:
                self.start_opt=self.opt.misses
                self.start_real=self.faults
            self.clock+=1
            name=self.arms[self.selected]
            if need and name!="ensemble":
                full=(self.cache-{key})|{ev}
                outside=full-self.caches[name]
                if name=="mark" and outside:
                    correct=self.rng.choice(tuple(outside))
                else:
                    correct=min(outside,key=self.frequency.__getitem__)
                self.cache.remove(key)
                self.cache.add(ev)
                self.cache.remove(correct)
                self.cache.add(key)
                return correct
        return ev


Attacker=base.Attacker


if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--count",type=int,default=12)
    ap.add_argument("--start",type=int,default=445351)
    ap.add_argument("--only",action="store_true")
    args=ap.parse_args()
    old=module("old")
    for cfg in CONFIGS:
        for arm in (["ensemble","mru","round","stack","mark","frequency","cold_scan","lru"]
                    if args.only else [12,18,30]):
            if args.only:
                Defender.arms=(arm,)
            else:
                Defender.armlen=arm
            data=[100-game(old.Attacker,Defender,cfg,s)[0]
                  for s in range(args.start,args.start+args.count)]
            print(cfg[0],arm,round(mean(data),3),flush=True)
