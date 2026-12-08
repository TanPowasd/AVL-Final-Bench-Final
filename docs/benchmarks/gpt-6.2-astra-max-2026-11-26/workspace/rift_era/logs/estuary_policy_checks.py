"""Exercise late-game branches of the packaged bot with public observation fixtures."""
from collections import Counter
import copy
from pathlib import Path
import sys

sys.path.insert(0, str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path("runtime/pkg").resolve()))
from bot import Bot
from rift_era.engine.catalog import Catalog
from rift_era.engine.determinism import primitive
from rift_era.engine.driver import economic_development_init
from rift_era.engine.economy import Economy
from rift_era.engine.initialization import initialize
from rift_era.engine.match import match_economy
from rift_era.engine.world import generate_candidate


def main():
    cat = Catalog()
    engine = match_economy(cat, initialize(cat, generate_candidate(17)), total_ticks=28800,
                           fingerprint_each_tick=False)
    econ = Economy(engine.state)
    init = primitive(economic_development_init(econ, "n0", engine.clock))
    opening = init["initial_observation"]
    bot = Bot(init)
    bot.decide(copy.deepcopy(opening))
    assert bot.arable
    bot.ru = 900000000
    bot.window, bot.cycle = 1200, 600
    bot.stock = Counter({g: 250000 for g in opening["world_pool"]["stock_mU"]})
    bot.stock["grain"] = 0
    bot.known = set(bot.tech)
    bot.special_need = {}
    bot.orders = []
    obs = copy.deepcopy(opening)
    obs["treasury_mU"] = 400000000
    facilities = {lid: f for f in obs["facilities"] for lid in f["line_ids"]}
    line_by_recipe = {}
    for line in obs["lines"]:
        line_by_recipe.setdefault(line["recipe"],line)
        if line["mode"] == "general":
            line["mode"] = "specialized"
    installed = Counter(l["recipe"] for l in obs["lines"])
    lab = line_by_recipe["P075"]
    facilities[lab["id"]]["profile_id"] = "S4"
    bot.refit(obs, facilities, installed)
    assert any(o.get("line_id") == lab["id"] and o.get("recipe") == "P079" for o in bot.orders)
    bot.orders = []
    bot.next_refit = 0
    lab["work_locked"] = True
    farm = line_by_recipe["P028"]
    facilities[farm["id"]]["profile_id"] = "S2"
    bot.refit(obs, facilities, installed)
    assert any(o.get("line_id") == farm["id"] and o.get("recipe") == "P029" for o in bot.orders)
    bot.orders = []
    bot.next_refit = 0
    bot.arable = False
    bot.refit(obs, facilities, installed)
    assert not any(o.get("recipe") == "P029" for o in bot.orders)
    first = facilities[line_by_recipe["P007"]["id"]]
    second = facilities[line_by_recipe["P070"]["id"]]
    for f in (first, second):
        f["work_locked"] = True
    obs["work"]["jobs"] = [{"kind": "upgrade_facility", "target_id": f["id"],
                            "elapsed_ticks": 180, "duration_ticks": 720} for f in (first, second)]
    bot.special_need = {}
    bot.capital(obs)
    assert bot.special_need["advanced_chip"] >= 20000
    assert bot.special_need["automation_module"] >= 20000
    assert sum(o["op"] == "upgrade_facility" for o in bot.orders) == 1
    bot.orders = []
    bot.ru = 76000
    bot.stock = Counter()
    hub = next(h for h in obs["hubs"] if h["id"] == bot.home)
    bot.trade(obs, hub)
    cash = 0
    for o in bot.orders:
        if o["op"] != "pool_buy":
            continue
        good, quantity = o["good"],o["qty_mU"]
        assert type(quantity) is int and 0 < quantity <= min(40000,obs["world_pool"]["stock_mU"][good])
        assert good not in bot.whole or quantity % 1000 == 0
        cash += (quantity*obs["world_pool"]["buy_price_ru_mU"][good]+999)//1000
    assert 0 < cash <= bot.ru
    assert len({o["id"] for o in bot.orders}) == len(bot.orders)
    if hasattr(bot,"water_policy"):
        hub["population_mU"] = 500000
        hub["satisfaction_mU"]["water"] = 820
        crop = line_by_recipe["P028"]
        for cycle in range(600,607):
            bot.cycle,bot.window,bot.orders = cycle,2*cycle,[]
            bot.water_policy(obs,hub)
            for order in bot.orders:
                if order.get("line_id") == crop["id"]:
                    crop["options"]["target_stock_mU"] = order["target_stock_mU"]
        assert crop["options"]["target_stock_mU"] == bot.crop_limits["grain"]
        hub["satisfaction_mU"]["water"] = 1000
        bot.stock["water"] = 200000
        resumed = False
        for cycle in range(607,650):
            bot.cycle,bot.window,bot.orders = cycle,2*cycle,[]
            bot.water_policy(obs,hub)
            resumed |= any(o.get("line_id") == crop["id"] and "target_stock_mU" not in o for o in bot.orders)
        assert resumed and not bot.crop_limits
    print("Passed high-grade lab, mechanization, terrain constraint, simultaneous construction, and cash-limited trade.")


if __name__ == "__main__":
    main()
