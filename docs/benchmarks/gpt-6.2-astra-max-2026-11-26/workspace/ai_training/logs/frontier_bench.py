"""Local tuning harness. Only normal observations are passed to the strategy."""
import json
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
import engine


def evaluate(opponent, seed, path):
    game = engine.Game(seed)
    p = engine._InProc(str(path), game.init_msg(0))
    other_path = engine.SOLO_NPC if opponent == "solo" else root / "agents" / "baselines" / (opponent + ".py")
    e = engine._InProc(str(other_path), game.init_msg(1))
    acts = [{}, {}]
    samples, errors = [], []
    for t in range(game.ticks):
        obs = game.step(acts)
        acts = [p.ask(obs[0]), e.ask(obs[1])]
        if "res" in obs[0]:
            errors.extend((t, r) for r in obs[0]["res"] if not r["ok"] and r.get("why"))
        if t % 672 == 0:
            m = p.bot.market
            w = obs[0]["wk"]
            fl = m.models.get(m.flag, {})
            samples.append(dict(t=t, q=m.q, cash=obs[0]["cash"], eq=obs[0]["eq"], rep=obs[0]["rep"],
                                share=w["my"]["share"], drop=w["my"]["drop"], price=fl.get("price"),
                                model=fl.get("id"), n=fl.get("N"), api=obs[0]["api"],
                                own=sum(m.power(k)*v for k,v in m.own.items()),
                                rented={k: v[3] for k, v in obs[0]["gpu"].items() if v[3]},
                                runs=[r[:4] for r in obs[0]["runs"] if r[0].startswith("series-")]))
    result = dict(seed=seed, opponent=opponent, me=game.value(0), other=game.value(1),
                  totals=game.players[0].tot, errors=errors, illegal=game.players[0].faults["illegal"], samples=samples,
                  models=[{k:m[k] for k in ("N", "D", "C", "pub", "price", "live")} for m in game.players[0].models])
    result["score"] = 100 * engine.s_share(result["me"]["value"], result["other"]["value"])
    p.kill()
    e.kill()
    return result


if __name__ == "__main__":
    tag, rival, source = sys.argv[1:4]
    for seed in map(int, sys.argv[4:]):
        r = evaluate(rival, seed, root / source)
        out = root / "logs" / f"frontier_{tag}_{rival}_{seed}.json"
        out.write_text(json.dumps(r), encoding="utf-8")
        print(seed, rival, round(r["me"]["value"]), round(r["me"]["C"], 5),
              round(r["score"], 2), "faults", r["errors"][:4], flush=True)
