"""Industrial and export policy for Rift Era. Quantities are in milliunits."""
from collections import Counter


def number(value):
    if isinstance(value, dict):
        n, d = value["$rational"]
        return n / d
    return value


class Bot:
    priorities = ("L01", "E02", "I01", "R02", "I02", "C01", "E01", "A01",
                  "R01", "C02", "A04", "R04", "I03", "E03", "C03", "F01",
                  "R03", "F02", "AI01", "R05", "C05", "R07")
    basket = {"food": .06, "water": .04, "consumer_goods": .03, "medicine": .01,
              "medical_supplies": .0025}
    quick_recipe = {"食品厂": "P031", "农场": "P028", "轻工厂": "P032",
                    "电站": "P070", "实验室": "P075", "制药厂": "P033",
                    "机械厂": "P011", "冶金厂": "P001", "材料厂": "P005"}

    def __init__(self, init):
        self.owner = init["owner"]
        self.home = self.owner + "-h0"
        self.index = 0
        cat = init["catalog"]
        self.recipes = {r["id"]: r for r in cat["industry"]["recipes"]}
        self.whole = {r["id"] for r in cat["industry"]["goods"] if r.get("indivisible")}
        self.tech = {r["id"]: r for r in cat["technology"]["technologies"]}
        self.tiers = {r["tier"]: r for r in cat["technology"]["research_tiers"]}
        self.profiles = {r["id"]: r for r in cat["industry"]["facility_profiles"]}
        self.last_build = -10
        self.settings_done = False

    def order(self, kind, op, **kwargs):
        self.index += 1
        self.orders.append(dict(kind=kind, op=op, id=str(self.index), **kwargs))

    def research(self, obs):
        res = obs["research"]
        occupied = {j["lab_id"] for j in res["validation"] if j["active"]}
        validating = {j["tech_id"] for j in res["validation"] if j["active"]}
        candidates = sorted(self.tech, key=lambda t: (
            self.priorities.index(t) if t in self.priorities else 100 + self.tech[t]["tier"], t))
        for line in obs["lines"]:
            lid = line["id"]
            if line["recipe"] not in ("P075", "P076", "P077", "P079", "P102") or lid in occupied or line["work_locked"]:
                continue
            current = res["focus"].get(lid)
            project = res["projects"].get(current, {})
            if current and project.get("theory_complete") and current not in self.known and current not in validating:
                spec = self.tiers[self.tech[current]["tier"]]
                self.special_need[spec["validation_good"]] = spec["validation_amount"] * 1000 + 3000
                if self.stock[spec["validation_good"]] >= spec["validation_amount"] * 1000:
                    self.order("research", "validate_project", line_id=lid, tech_id=current)
                    validating.add(current)
                    continue
            if current and current not in self.known and current not in validating:
                continue
            for t in candidates:
                spec = self.tech[t]
                if t in self.known or t in validating or res["projects"].get(t, {}).get("theory_complete"):
                    continue
                if set(spec["requires_all"]) <= self.known and (not spec["requires_any"] or self.known.intersection(spec["requires_any"])):
                    self.order("research", "set_focus", line_id=lid, tech_id=t, sec_mode="open")
                    break
        for j in res["validation"]:
            if j["active"]:
                spec = self.tiers[self.tech[j["tech_id"]]["tier"]]
                self.special_need[spec["validation_good"]] = spec["validation_amount"] * 1000 + 3000

    def development(self, obs, hub):
        facilities = obs["facilities"]
        kinds = {l: f for f in facilities for l in f["line_ids"]}
        counts = Counter()
        for line in obs["lines"]:
            rid = line["recipe"]
            fac = kinds[line["id"]]
            default = self.quick_recipe.get(fac["facility_type"])
            if default == "P070" and fac["profile_id"] == "S2" and {"E02", "L01"} <= self.known:
                default = "P112"
            counts[rid or default] += 1
            if rid is None and default and not line["work_locked"] and not line["under_construction"]:
                spec = self.recipes[default]
                if set(spec["requires_all"]) <= self.known and all(self.stock[g] >= number(q) * 1000 for g, q in spec["installed"].items()):
                    self.order("industry", "set_line", line_id=line["id"], recipe=default, mode="general")
        if self.window - self.last_build < 4 or len(obs["work"]["jobs"]) >= 4:
            return
        houses = sum(f["facility_type"] == "housing" and f["commissioned"] for f in facilities)
        slots = 20 + 2 * houses - sum(f["facility_type"] != "housing" for f in facilities)
        pending = Counter(f["facility_type"] for f in facilities if not f["commissioned"])
        workers = hub["population_mU"] / 1000
        labs = min(3, max(1, round(hub["skills_mU"]["engineer"] / 3200)))
        needs = [
            ("实验室", "S1", counts["P075"] < labs),
            ("电站", "S2", {"E02", "L01"} <= self.known and counts["P112"] < max(3, int(workers / 50))),
            ("食品厂", "S1", counts["P031"] < min(16, workers * .022 + 1)),
            ("农场", "S1", counts["P028"] < min(15, counts["P031"] * .92 + 1)),
            ("轻工厂", "S1", counts["P032"] < min(8, workers * .010 + .3)),
            ("机械厂", "S1", counts["P011"] < 2),
            ("制药厂", "S2", {"A04", "L01"} <= self.known and counts["P033"] < 2)]
        for kind, profile, wanted in needs:
            if not wanted or pending[kind]:
                continue
            if slots < 1:
                if pending["housing"]:
                    return
                kind, profile = "住宅区", "P110"
            cost = {"steel": 5, "cement": 20} if profile == "P110" else self.profiles[profile]["build"]
            if all(self.stock[g] >= (number(q) + (2 if g == "basic_parts" else 0)) * 1000 for g, q in cost.items()):
                self.order("industry", "build_facility", hub_id=self.home, facility_type=kind, profile_id=profile)
                self.last_build = self.window
            break

    def trade(self, obs, hub):
        if self.window % 2:
            return
        pool = obs["world_pool"]
        pop = hub["population_mU"]
        stock = self.stock
        reserve = {"coal": 54000, "iron_ore": 18000, "copper_ore": 9000, "stone": 8000, "quartz": 6500,
                   "water": 62000, "biomass": 9000, "grain": max(25000, int(pop * .14)),
                   "steel": 23000, "copper": 7000, "cement": 28000, "glass": 6000,
                   "chemicals": 9500, "basic_parts": 9500, "lab_supplies": 8500}
        for good, factor in self.basket.items():
            reserve[good] = max(reserve.get(good, 0), int(pop * factor * 3.7))
        for good, q in self.special_need.items():
            reserve[good] = max(q, reserve.get(good, 0))
        reserves = sum(q for a, c, q in obs["cash_accounts"] if (a, c) == ("reserves", "RU"))
        scarce = {"food": (pop * .12 + 2000, pop * .26), "grain": (pop * .05, pop * .12),
                  "coal": (8000, 21000), "water": (8500, 24000),
                  "basic_parts": (2300, 5500), "cement": (700, 1600),
                  "medicine": (pop * .011, pop * .032), "medical_supplies": (pop * .0014, pop * .0065)}
        for g, qty in self.special_need.items():
            scarce[g] = (qty, qty + 2000)
        for g, (low, target) in scarce.items():
            if stock[g] >= low:
                continue
            price = pool["buy_price_ru_mU"][g]
            q = min(40000, pool["stock_mU"][g], int(target - stock[g]), int(reserves * 1000 // price))
            if g in self.whole:
                q -= q % 1000
            if q > 0:
                self.order("trade", "pool_buy", hub_id=self.home, good=g, qty_mU=q)
                reserves -= (q * price + 999) // 1000
        if pool["cash_ru_mU"] > 2000:
            for good, qty in stock.items():
                if good not in pool["sell_price_ru_mU"]:
                    continue
                q = min(40000, qty - reserve.get(good, 0))
                if good in self.whole:
                    q -= q % 1000
                if q >= 300:
                    self.order("trade", "pool_sell", hub_id=self.home, good=good, qty_mU=q)
        cash = obs["treasury_mU"]
        if reserves < 3500000 and cash > 12000000:
            self.order("finance", "fx", side="buy_ru", currency=self.owner,
                       amount_mU=min(cash // 6, 6000000))
        elif cash < 4000000 and reserves > 5000000:
            self.order("finance", "fx", side="sell_ru", currency=self.owner,
                       amount_mU=min(reserves // 2, 8000000))

    def decide(self, obs):
        self.window = obs["window"]
        self.orders = []
        self.stock = Counter({g: q for h, b, g, q in obs["inventory"] if h == self.home and b == "available"})
        self.known = set(obs["research"]["known"])
        self.special_need = {}
        hub = next(h for h in obs["hubs"] if h["id"] == self.home)
        if not self.settings_done:
            self.order("governance", "fiscal_policy", tax_rate_bp=500,
                       welfare_budget_mU=1000000, maint_budget_mU=10**10)
            self.order("governance", "autonomy", region_id=hub["region_id"], autonomy_mU=200)
            for company in obs["corporate_finance"]["payout_policies"]:
                self.order("finance", "dividend", company=company, payout_mU=850)
            self.settings_done = True
        self.research(obs)
        self.development(obs, hub)
        self.trade(obs, hub)
        return self.orders[:256]
