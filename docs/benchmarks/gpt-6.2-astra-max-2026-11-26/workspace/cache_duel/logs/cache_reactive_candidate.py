"""A guarded response to attackers that revisit short-term pages after real misses."""
from cache_revision_lab import module
base=module("new")


class FeedbackGuard:
    def __init__(self,c,k):
        self.c=c
        self.opt=base.PrefixOpt(c,k)
        self.misses=0
        self.rates=[[2.,4.],[2.,4.]]
        self.previous=None
        self.active=False
        self.checkpoint=0
        self.entry=0.
        self.start_o=self.start_m=0
        self.cool_until=0

    def observe(self,t,key,hit,last):
        c=self.c
        self.opt.add(t,key)
        self.misses+=not hit
        if self.previous is not None:
            row=self.rates[self.previous]
            row[0]=.994*row[0]+(last>=0 and t-last<=max(3,c//4))
            row[1]=.994*row[1]+1
        self.previous=hit
        if t<max(8*c,self.cool_until) or t%4:
            return
        miss,good=self.rates
        lift=miss[0]/miss[1]-good[0]/good[1]
        ratio=self.opt.misses/max(1,self.misses)
        if self.active:
            if t>=self.checkpoint:
                recent=(self.opt.misses-self.start_o+1)/(self.misses-self.start_m+2)
                if recent<self.entry-.055 or (lift<.055 and recent<self.entry+.035):
                    self.active=False
                    self.cool_until=t+18*c
                self.checkpoint=t+max(80,16*c)
                self.start_o,self.start_m=self.opt.misses,self.misses
        elif lift>.18 and ratio<.44 and min(miss[1],good[1])>max(16,c//2):
            self.active=True
            self.entry=ratio
            self.checkpoint=t+max(96,18*c)
            self.start_o,self.start_m=self.opt.misses,self.misses


class Defender(base.Defender):
    def __init__(self,*args):
        super().__init__(*args)
        self.guard=FeedbackGuard(*args[:2])
    def step(self,t,key,hit,full):
        self.guard.observe(t,key,hit,self.last[key])
        ev=super().step(t,key,hit,full)
        if not self.guard.active or not full:
            return ev
        real=(self.cache-{key})|{ev}
        v=min(real-self.caches["mark"],key=self.frequency.__getitem__)
        if v!=ev:
            self.cache.remove(v)
            self.cache.add(ev)
        return v


Attacker=base.Attacker
