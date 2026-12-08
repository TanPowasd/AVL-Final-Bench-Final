"""Economic diagnostics on a full or isolated local world. Run from rift_era."""
from dataclasses import replace
from pathlib import Path
import argparse
import collections
import importlib.util
import json
import sys
import time

sys.path.insert(0, str(Path("runtime/pkg").resolve()))
from rift_era.engine.catalog import Catalog
from rift_era.engine.determinism import primitive
from rift_era.engine.driver import economic_development_init
from rift_era.engine.economy import Economy
from rift_era.engine.initialization import initialize
from rift_era.engine.match import match_economy
from rift_era.engine.world import generate_candidate


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bot")
    ap.add_argument("log")
    ap.add_argument("--ticks", type=int, default=2000)
    ap.add_argument("--seed", type=int, default=17)
    ap.add_argument("--seat", type=int, default=0)
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--period", type=int, default=100)
    ap.add_argument("--stop-at", type=int)
    args = ap.parse_args()
    owner = f"n{args.seat}"
    home = owner + "-h0"
    world = generate_candidate(args.seed)
    if not args.full:
        hubs = {k: h for k, h in world.hubs.items() if h.owner == owner}
        regions = {k: (r if r.sovereign == owner else replace(r, sovereign=None)) for k, r in world.regions.items()}
        world = replace(world, regions=regions, country_regions={owner: world.country_regions[owner]}, hubs=hubs,
                        routes={k: r for k, r in world.routes.items() if r.a in hubs and r.b in hubs},
                        city_states=(), coastal_hubs=tuple(h for h in world.coastal_hubs if h in hubs))
    catalog = Catalog()
    engine = match_economy(catalog, initialize(catalog, world), total_ticks=args.ticks, fingerprint_each_tick=False)
    economy = Economy(engine.state)
    source = Path(args.bot) / "bot.py"
    spec = importlib.util.spec_from_file_location("trace_policy", source)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    bot = mod.Bot(economic_development_init(economy, owner, engine.clock))
    rejections = collections.Counter()
    elapsed_max = 0
    commands = {}
    start = time.monotonic()
    out = Path(args.log).open("w", encoding="utf8", buffering=1)
    stop = min(args.ticks,args.stop_at or args.ticks)
    for tick in range(stop):
        batch = None
        if tick % 5 == 0:
            obs = primitive(engine.state.observations[owner]) if tick else primitive(economy.observation(owner, tick=tick, window=tick//5))
            obs.update(type="obs", cycle=tick//10)
            for receipt in obs["command_receipts"]:
                if receipt["status"] == "REJECTED":
                    old = commands.get(receipt["id"], {})
                    rejections[str((old.get("op"), old.get("facility_type", old.get("good", "")), receipt["code"]))] += 1
            begin = time.perf_counter()
            orders = bot.decide(obs)
            elapsed_max = max(elapsed_max, time.perf_counter()-begin)
            commands = {o["id"]: o for o in orders}
            if orders:
                batch = {owner: orders}
        engine.step(batch)
        if tick % args.period != args.period - 1 and tick not in (9, 39):
            continue
        s = engine.state
        n = s.national_power
        row = n.rows[owner][-1]
        obs = s.observations[owner]
        hub = next(h for h in obs["hubs"] if h["id"] == home)
        stock = {g:round(q/1000,1) for h,b,g,q in obs["inventory"] if h == home and b == "available"}
        cash = {a + "/" + c: round(q/1000) for a,c,q in obs["cash_accounts"] if q >= 100000}
        data = {"tick": tick+1, "wall": round(time.monotonic()-start,1),
                "U": round(float(row.total), 3), "VA": round(float(row.va),2),
                "nfa": round(float(row.nfa_ru)), "ctrl": round(float(row.control),2),
                "phi": round(float(n.phi(owner, tick//10)),4), "pop": hub["population_mU"]/1000,
                "support": hub["support_mU"], "satisfaction": hub["satisfaction_mU"],
                "pollution": hub["pollution_mU"], "warehouse": round(float(s.warehouse_load()[home])/1000),
                "stock": stock, "cash": cash, "fx": obs["macroeconomy"]["exchange_ru_mU"], 
                "pool": {g: obs["world_pool"]["stock_mU"].get(g,0)//1000 for g in
                         ("water","grain","food","fertilizer","natural_gas","medical_supplies","precision_pack","lab_supplies")},
                "pool_cash": round(obs["world_pool"]["cash_ru_mU"]/1000),
                "facility_profiles": dict(collections.Counter(f["profile_id"] for f in obs["facilities"])),
                "modes": dict(collections.Counter(l["mode"] or "other" for l in obs["lines"])),
                "rate": round(float(s.rates[owner]),3), "projects": obs["research"]["projects"],
                "recipes": dict(collections.Counter(l["recipe"] or "idle" for l in obs["lines"])),
                "generation": {l["id"]: l["plant"]["generation_mU"] for l in obs["lines"] if "plant" in l},
                "waiting": obs["work"]["jobs"], "rejections": dict(rejections), "max_ms": round(elapsed_max*1000,3)}
        out.write(json.dumps(primitive(data), ensure_ascii=True)+"\n")
    s.audit()
    if stop == args.ticks:
        print("complete", args.log, "V", float(n.trajectories[owner].value(n.phi(owner,args.ticks//10-1))))
    else:
        print("checkpoint", args.log, "tick",stop,"U",float(row.total))


if __name__ == "__main__":
    main()
