"""Measured tweaks to the injection schedule, isolated for paired trials."""
import math
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'submissions'))
import cache_duel as base


class Churn(base.Churn):
    adjustment = 0.65
    finish = 0.75
    patience = 0.8
    cash = True
    def __init__(self,*args):
        super().__init__(*args)
        self.initial_interval = self.interval
        self.miss_history = []
        self.last_swapped = -2*self.c
        self.signal = 0.0

    def request(self,hit):
        if self.steps and not hit:
            self.miss_history.append(self.steps)
        while self.miss_history and self.steps-self.miss_history[0]>=self.c:
            self.miss_history.pop(0)
        c=self.c
        # Holes created a few requests ago are more likely still unprobed.
        load = sum(1-(self.steps-i)/c for i in self.miss_history)
        wanted = max(.65,c/(2*self.initial_interval)**.5)
        factor = max(.35,min(2.5,1+self.adjustment*(load/wanted-1)))
        self.interval = self.initial_interval*factor
        self.wind_down = self.finish*c*math.sqrt(self.initial_interval)
        # Once only a couple of untested pages remain, finish the sweep.
        if self.hits>self.patience*c and self.age < 2.5*self.initial_interval:
            self.interval = 10**7
        return super().request(hit)


Attacker=base.Attacker
Defender=base.Defender
