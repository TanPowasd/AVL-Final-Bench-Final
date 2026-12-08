"""Candidate working-set generator used in paired in-process trials."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"submissions"))
import cache_duel as base


class ShieldedWalk:
    """A witness pays once per pair of new pages, even with feedback probes."""

    def __init__(self, rng, c, labels, recent, width, probes):
        self.rng = rng
        self.c = c
        self.w = min(width, max(1, min(c, len(labels)-c)//2))
        self.probes = probes
        pool = list(dict.fromkeys(recent + labels))
        self.prior = pool[:c]
        self.reserve = labels
        self.cursor = 0
        self.parked = []
        self.lost = set()
        self.pending = []
        self.protected = []
        self.used = set()
        self.last = self.previous = self.likely = None
        self.budget = 0
        self.step = 0
        self.spread = 0.30

    def next_round(self):
        w = self.w
        candidates = [p for p in self.prior if p not in self.lost]
        self.rng.shuffle(candidates)
        saved = self.parked
        paid_count = min(w if saved else w+1, len(self.reserve)-self.c-len(saved))
        dropped = candidates[:paid_count]
        common = candidates[paid_count:]
        clean = set(self.prior) | set(saved)
        paid=[]
        while len(paid) < paid_count:
            p = self.reserve[self.cursor]
            self.cursor = (self.cursor + 1) % len(self.reserve)
            if p not in clean:
                paid.append(p)
                clean.add(p)
        # An initial clean access starts the round. Delay the paid accesses
        # until there are several plausible pages for the witness to discard.
        prefix = list(saved)
        if not prefix and paid:
            prefix.append(paid.pop())
        middle = common[:min(len(common), max(1, round(self.spread*self.c)))]
        rest = common[len(middle):]
        center = [(p, False) for p in middle] + [(p, True) for p in paid]
        self.rng.shuffle(center)
        schedule = [(p, False) for p in prefix] + center + [(p, False) for p in rest]
        self.pending = schedule[::-1]
        self.prior = [x for x,_ in schedule]
        self.parked = dropped if saved else dropped[1:]
        self.lost = set()
        self.protected = []
        self.budget = 0

    def request(self, hit):
        if self.last is not None:
            if not hit:
                self.used.clear()
                self.budget = self.probes
                self.likely = self.previous
            self.used.add(self.last)
        if not self.pending:
            self.next_round()
        if self.budget and len(self.protected)>1:
            choices = [p for p in self.protected if p not in self.used]
            if choices:
                self.budget -= 1
                self.previous = self.last
                if self.likely in choices and self.rng.random()<.50:
                    self.last = self.likely
                elif self.rng.random()<.20:
                    self.last = choices[-1]
                else:
                    self.last = self.rng.choice(choices)
                return self.last
        self.budget = 0
        self.previous = self.last
        p, paid = self.pending.pop()
        if paid and self.protected:
            victim = self.rng.choice(self.protected)
            self.protected.remove(victim)
            self.lost.add(victim)
        self.protected.append(p)
        self.last=p
        return p


class Attacker(base.Attacker):
    def begin_cover(self,t,recent):
        c = self.c
        left = max(1,self.length-t)
        width = max(1,round(0.55*c*(c/left)**0.5))
        probes = min(c,max(5,round(min(2*c/(width+1),left/(2*c*width)))))
        self.cover = ShieldedWalk(self.rng,c,self.labels,recent,width,probes)
        self.mode = "cover"

    def try_learning(self,t,recent):
        self.begin_cover(t,recent)


Defender=base.Defender
