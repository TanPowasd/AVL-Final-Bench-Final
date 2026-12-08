"""Paired development trials using the public Frontier Lab simulation."""
import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "engine"))
import engine


def run(path, opponent, seed):
    game = engine.Game(seed)
    rival = path if opponent == "mirror" else engine.SOLO_NPC if opponent == "solo" else ROOT / "agents" / "baselines" / (opponent + ".py")
    left = engine._InProc(str(path), game.init_msg(0))
    right = engine._InProc(str(rival), game.init_msg(1))
    actions = [{}, {}]
    shares = []
    by_job = {}
    dollars = []
    receipts = []
    try:
        for t in range(game.ticks):
            obs = game.step(actions)
            a = obs[0]
            for name, status, done, target, tok, eff, ck, cards in a["runs"]:
                if not name.startswith("series-"):
                    continue
                job = by_job.setdefault(name, {"start": t, "last": t, "D": 0., "card_hours": 0, "stalled": 0, "fails": 0, "preempts": 0})
                if status == "running" and cards:
                    job["card_hours"] += cards
                    if done <= job["D"] + .00001:
                        job["stalled"] += cards
                job["D"], job["last"] = done, t
            for ev in a.get("ev", ()):
                job = by_job.get(ev.get("run"))
                if job and ev["type"] in ("failure", "preempt"):
                    job["fails" if ev["type"] == "failure" else "preempts"] += 1
            for res in a.get("res", ()):
                if not res["ok"] and res.get("why"):
                    receipts.append((t, res))
            if "wk" in a:
                wk = a["wk"]
                shares.append([t, wk["demand"], wk["my"]["share"], wk["my"]["drop"], a["cash"], a["rep"]])
            if (t+1) % 2190 == 0:
                dollars.append([t, game.value(0), dict(game.players[0].tot)])
            # Baselines and submissions see serialized observations in the normal
            # runner. Reuse that interface. Do not pass the Game into either bot.
            actions = [left.ask(a), right.ask(obs[1])]
        p = game.players[0]
        v, other = game.value(0), game.value(1)
        return dict(seed=seed, opponent=opponent, me=v, other=other, faults=p.faults["illegal"],
                    errors=receipts, bankrupt=p.bankrupt, totals=p.tot, jobs=by_job, weeks=shares, quarters=dollars,
                    cap_score=100*v["C"], adv_score=100*engine.s_share(v["value"],other["value"]),
                    models=[{k:m[k] for k in ("N","D","C","pub","price","live")} for m in p.models])
    finally:
        left.kill()
        right.kill()


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("tag")
    ap.add_argument("opponent", choices=["merchant","scaling","blank","solo","mirror"])
    ap.add_argument("source")
    ap.add_argument("seeds", type=int, nargs="+")
    args = ap.parse_args()
    for seed in args.seeds:
        res = run((ROOT / args.source).resolve(), args.opponent, seed)
        (ROOT / "logs" / f"trial_{args.tag}_{args.opponent}_{seed}.json").write_text(json.dumps(res),encoding="utf-8")
        print(seed,args.opponent,round(res["cap_score"],3),round(res["adv_score"],3),round(res["me"]["value"]),res["faults"],res["bankrupt"],flush=True)
