"""Estimate the entry cost for recently competitive cache predictors."""
from cache_revision_lab import *


def make_guard(margin):
    path = ROOT.parent/"submissions"/"cache_duel.py"
    text=path.read_text(encoding='utf-8')
    key='        choice = min(self.loss, key=self.loss.__getitem__)'
    replacement=key+'''
        fresh = ("round", "hot_loop", "stack")
        if choice in fresh and choice != self.leader:
            incumbent = min((n for n in self.loss if n not in fresh),key=self.loss.__getitem__)
            if self.loss[choice] + MARGIN * (1 + .055 * self.loss[incumbent]) > self.loss[incumbent]:
                choice = incumbent'''
    ctx=dict(__name__="guard", MARGIN=margin)
    exec(compile(text.replace(key,replacement),str(path),"exec"),ctx)
    return ctx["Defender"]


if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--count",type=int,default=8)
    ap.add_argument("--start",type=int,default=443205)
    args=ap.parse_args()
    vs = [module("old").Defender]+[make_guard(m) for m in [0,1,3,7]]
    for case in ["interleaved","phase_mix","moving_perms","self_trace","bursts","conditional","offset_perms"]:
        for cfg in CONFIGS:
            vals=[]
            for seed in range(args.start,args.start+args.count):
                tr=list(sequence(case,cfg,seed,module("old")))
                o=belady_misses(tr,cfg[0])
                vals.append([100*o/defense(v,tr,cfg,seed) for v in vs])
            print(case,cfg[0],[round(mean(v),2) for v in zip(*vals)],flush=True)
