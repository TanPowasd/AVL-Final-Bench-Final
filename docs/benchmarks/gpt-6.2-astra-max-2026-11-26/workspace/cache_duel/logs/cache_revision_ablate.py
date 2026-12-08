"""Paired tests of optional defender policies and a saturation endgame."""
from statistics import mean
import argparse
import json
from cache_revision_lab import CONFIGS, ROOT, module, attack, defense, sequence, belady_misses
import cache_pressure_candidate as pressure


def defender_test(count, start):
    orig, current = module("old"), module("new")
    class WithoutBackground(current.Defender):
        def __init__(self, *args):
            super().__init__(*args)
            self.caches.pop("background")
            self.loss.pop("background")
    rows = []
    for case in ["phase_mix", "interleaved", "cold_loops", "self_trace", "skew_shift", "moving_perms"]:
        for cfg in CONFIGS:
            vals = []
            for seed in range(start, start + count):
                tr = list(sequence(case, cfg, seed, orig))
                opt = belady_misses(tr, cfg[0])
                scores = [100 * opt / defense(d, tr, cfg, seed)
                          for d in (current.Defender, WithoutBackground)]
                vals.append(scores)
                rows.append([case, cfg[0], seed, *scores])
            print(case, cfg[0], [round(mean(v), 3) for v in zip(*vals)], flush=True)
    (ROOT / "results" / "revision_ablate_background.json").write_text(json.dumps(rows))


def attack_test(count, start):
    base = module("new")
    class Stop(base.Churn):
        multiplier = 1.
        adjust = 0.
        def __init__(self, *args):
            super().__init__(*args)
            self.base_interval = self.interval
            self.recent_misses = []
            self.returns = [0.]
            total = 0.
            c = self.c
            for left in range(1, min(self.horizon, 12 * c) + 1):
                value = 1 + total / c
                self.returns.append(value)
                total += value
                if left >= c:
                    total -= self.returns[left - c + 1]

        def request(self, hit):
            c = self.c
            if self.steps and not hit:
                self.recent_misses.append(self.steps)
            while self.recent_misses and self.steps-self.recent_misses[0] >= c:
                self.recent_misses.pop(0)
            load = sum(1 - (self.steps-t)/c for t in self.recent_misses)
            target = max(.65, c / (2*self.base_interval)**.5)
            self.interval = self.base_interval * max(.35, min(2.5, 1+self.adjust*(load/target-1)))
            left = self.horizon - self.steps
            if 0 < left < len(self.returns) and hit and self.hits >= c-2:
                # Cease cold additions if a single remaining cascade is
                # unlikely to pay for an extra optimal miss.
                if self.returns[left] < self.multiplier * self.parent.misses / max(1,self.parent.opt.misses):
                    self.horizon = self.steps
            return super().request(hit)
    class Player(base.Attacker):
        def request(self, t, hit):
            Stop.parent = self
            return super().request(t, hit)
    original = base.Churn
    for cfg in CONFIGS:
        modes = [('before', 0, 0), ('stop', 1, 0), ('early', 1.2, 0),
                 ('light', .8, 0), ('adj1', 1, .25), ('adj2', 1, .6), ('adj3', 1, -.25)]
        values = []
        for label, price, adjust in modes:
            base.Churn = original if label == 'before' else Stop
            Stop.multiplier, Stop.adjust = price, adjust
            row = [attack(Player, cfg, seed, 'rand')[0] for seed in range(start,start+count)]
            values.append(row)
            ref = values[0]
            delta = [x-y for x,y in zip(row,ref)]
            print(cfg[0],label,round(mean(row),4),round(mean(delta),4),flush=True)
        path = ROOT/'results'/('revision_rand_sweep_'+str(start)+'_'+str(cfg[0])+'.json')
        path.write_text(json.dumps(dict(modes=modes,values=values)))


if __name__ == "__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("kind",choices=["attack","defense"])
    ap.add_argument("--count",type=int,default=16)
    ap.add_argument("--start",type=int,default=57801)
    args=ap.parse_args()
    (attack_test if args.kind=="attack" else defender_test)(args.count,args.start)
