"""Counterfactual comparisons of retired pages at cache-sized pulse boundaries."""
from cache_revision_lab import *


if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--count",type=int,default=120)
    ap.add_argument("--start",type=int,default=899747)
    args=ap.parse_args()
    base=module("new")
    original=base.Churn
    class Alternative(original):
        prefer_all=False
        def __init__(self,*args):
            super().__init__(*args)
            self.retired={}
        def request(self,hit,price):
            p=self.parent
            old_index=self.reserve_index
            incoming=self.waiting[old_index]
            slot=(self.index-1-self.burst_index)%self.c
            result=super().request(hit,price)
            if self.reserve_index==old_index and len(self.waiting)>1:
                return result
            if result != incoming:
                return result
            current=p.t
            minimum=0 if self.prefer_all else self.c
            candidates=[k for k,(_,m) in self.retired.items()
                        if (hit and self.pre_hits>=self.c-2 or p.misses-m>=minimum)
                        and p.opt.free(current,k)]
            if candidates and not p.opt.free(current,result):
                key=min(candidates,key=lambda k:self.retired[k][1])
                j,_=self.retired.pop(key)
                assert self.waiting[j]==key
                self.waiting[j]=result
                self.pages[slot]=key
                result=key
                self.stats['reused']+=1
            self.retired.pop(incoming,None)
            self.retired[self.waiting[old_index]]=(old_index,p.misses)
            self.stats['opportunities']+=1
            return result
    class Player(base.Attacker):
        def request(self,t,hit):
            self.t=t
            Alternative.parent=self
            if hasattr(self,"churn"):
                self.churn.pre_hits=self.churn.hits
            else:
                Alternative.pre_hits=0
            return super().request(t,hit)
    for cfg in CONFIGS:
        cols=[]
        for label in ("before","safe","all"):
            stats=Counter()
            Alternative.stats=stats
            Alternative.prefer_all=label=="all"
            base.Churn=original if label=="before" else Alternative
            vals=[attack(Player,cfg,s,'rand')[0] for s in range(args.start,args.start+args.count)]
            cols.append(vals)
            print(cfg[0],label,round(mean(vals),4),stats,flush=True)
