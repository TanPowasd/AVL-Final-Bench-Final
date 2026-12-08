"""Construct a standalone candidate with a feedback-aware marking fallback."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
source=(root.parent/"submissions"/"cache_duel.py").read_text(encoding="utf-8")
guard='''
class FeedbackGuard:
    """Protect visited pages when a miss repeatedly triggers immediate re-probes."""

    def __init__(self, c, k):
        self.c = c
        self.opt = PrefixOpt(c, k)
        self.misses = 0
        self.rates = [[2.0, 4.0], [2.0, 4.0]]
        self.previous_hit = None
        self.previous_round = None
        self.turnover = None
        self.active = False
        self.checkpoint = self.cool_until = 0
        self.entry = 0.0
        self.start_opt = self.start_misses = 0

    def observe(self, t, key, hit, last, marked):
        c = self.c
        if len(marked) == c and key not in marked:
            if self.previous_round is not None:
                clean = len(marked - self.previous_round)
                self.turnover = clean if self.turnover is None else 0.65 * self.turnover + 0.35 * clean
            self.previous_round = marked.copy()
        self.opt.add(t, key)
        self.misses += not hit
        if self.previous_hit is not None:
            row = self.rates[self.previous_hit]
            row[0] = 0.994 * row[0] + (last >= 0 and t - last <= max(3, c // 4))
            row[1] = 0.994 * row[1] + 1
        self.previous_hit = hit
        if t % 4 or t < max(8 * c, self.cool_until) or self.turnover is None:
            return
        miss, good = self.rates
        lift = miss[0] / miss[1] - good[0] / good[1]
        if self.active:
            if t < self.checkpoint:
                return
            recent = (self.opt.misses - self.start_opt + 1) / (self.misses - self.start_misses + 2)
            if (recent < self.entry - 0.055 or self.turnover > 2.25
                    or (lift < 0.055 and recent < self.entry + 0.035)):
                self.active = False
                self.cool_until = t + 18 * c
            self.checkpoint = t + max(80, 16 * c)
        else:
            # Protection pays when a round introduces about one fresh page.
            # With high turnover too few unmarked victims remain to choose from.
            ratio = self.opt.misses / max(1, self.misses)
            if (self.turnover > 1.5 or lift <= 0.18 or ratio >= 0.44
                    or min(miss[1], good[1]) <= max(16, c // 2)):
                return
            self.active = True
            self.entry = ratio
            self.checkpoint = t + max(96, 18 * c)
        self.start_opt, self.start_misses = self.opt.misses, self.misses

'''
source=source.replace("class Defender:",guard+"\nclass Defender:")
source=source.replace("        self.stack_value = StackValue(capacity)",
                      "        self.stack_value = StackValue(capacity)\n        self.guard = FeedbackGuard(capacity, universe)")
source=source.replace("        marked = self.marked\n","        marked = self.marked\n        self.guard.observe(t, key, hit, self.last[key], marked)\n")
source=source.replace("                outside = self.cache - self.caches[self.leader]",
                      '                policy = "mark" if self.guard.active else self.leader\n                outside = self.cache - self.caches[policy]')
while "\n\n\n\n" in source:
    source=source.replace("\n\n\n\n","\n\n\n")
dest=root/"agents"/"submissions"/"cache_verified_r2_candidate.py"
dest.write_bytes(source.encode("utf-8"))
print(dest.name, len(dest.read_bytes()))
