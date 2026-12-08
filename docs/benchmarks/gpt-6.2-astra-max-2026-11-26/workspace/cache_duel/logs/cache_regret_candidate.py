"""Try a larger switching margin when the current policy is already near OPT."""
from pathlib import Path

path=Path(__file__).resolve().parents[1]/"agents"/"submissions"/"cache_verified_r2_candidate.py"
source=path.read_text(encoding="utf-8")
source=source.replace("            if self.loss[choice] + 1 + 0.055 * self.loss[reference] > self.loss[reference]:",
'''            margin = 1 + 0.055 * self.loss[reference]
            if self.guard.opt.misses > 0.80 * self.guard.misses:
                margin *= 3
            if self.loss[choice] + margin > self.loss[reference]:''')
ctx=dict(__name__="margin_trial")
exec(compile(source,str(path),"exec"),ctx)
Attacker,Defender=ctx["Attacker"],ctx["Defender"]
