"""Industrial and export policy for Rift Era. Quantities are in milliunits."""
from collections import Counter, deque
from math import ceil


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
                    "机械厂": "P011", "冶金厂": "P001", "材料厂": "P005", "化工厂": "P007"}

    def __init__(self, init):
        self.owner = init["owner"]
        self.home = self.owner + "-h0"
        self.index = 0
        cat = init["catalog"]
        self.extraction = cat["runtime_rules"]["extraction"]
        self.recipes = {r["id"]: r for r in cat["industry"]["recipes"]}
        self.whole = {r["id"] for r in cat["industry"]["goods"] if r.get("indivisible")}
        self.tech = {r["id"]: r for r in cat["technology"]["technologies"]}
        self.tiers = {r["tier"]: r for r in cat["technology"]["research_tiers"]}
        self.profiles = {r["id"]: r for r in cat["industry"]["facility_profiles"]}
        self.last_build = -10
        region = init["map"]["hubs"][self.home]["region"]
        self.arable = init["map"]["terrain_by_region"].get(region) in ("plain", "hill")
        self.horizon = init["clock"]["total_ticks"] // 10
        self.settings_done = False
        self.investment = None
        self.grid_history = deque(maxlen=12)
        self.exchange_history = deque(maxlen=48)
        self.mobilization_change = -20
        self.training_after = 0
        self.export_goods = set(self.basket) | {"grain", "coal", "fuel", "ammunition", "vehicle"}
        self.build_materials = set(self.profiles["S4"]["build"])

    def order(self, kind, op, **kwargs):
        self.index += 1
        self.orders.append(dict(kind=kind, op=op, id=str(self.index), **kwargs))

    def research(self, obs):
        res = obs["research"]
        occupied = {j["lab_id"] for j in res["validation"] if j["active"]}
        validating = {j["tech_id"] for j in res["validation"] if j["active"]}
        candidates = sorted(self.tech, key=lambda t: (
            self.priorities.index(t) if t in self.priorities else 100 + self.tech[t]["tier"], t))
        research_lines = [l for l in obs["lines"] if l["recipe"] in ("P075", "P076", "P077", "P079", "P102")]
        hub = next(h for h in obs["hubs"] if h["id"] == self.home)
        engineers = hub["skills_mU"]["engineer"] * .65
        free_engineers = engineers - 2000 * len(occupied)
        taken = {t for t in res["focus"].values() if t not in self.known}
        available = [l for l in research_lines if l["id"] not in occupied and not l["work_locked"]]
        ready = [t for t, p in res["projects"].items() if p["theory_complete"] and t not in self.known and t not in validating]
        ready.sort(key=lambda t: candidates.index(t))
        # Give the lab which already holds a completed theory its own validation.
        # Otherwise changing focus on a different lab throws away partial theory.
        available.sort(key=lambda l: (res["focus"].get(l["id"]) not in ready, l["id"]))
        for line in available:
            lid = line["id"]
            current = res["focus"].get(lid)
            if ready and not validating:
                t = ready[0]
                spec = self.tiers[self.tech[t]["tier"]]
                self.special_need[spec["validation_good"]] = spec["validation_amount"] * 1000 + 3000
                if self.stock[spec["validation_good"]] >= spec["validation_amount"] * 1000 and free_engineers >= 2000:
                    if line["paused"]:
                        self.order("industry", "set_line", line_id=lid, recipe=line["recipe"], mode="general")
                    self.order("research", "validate_project", line_id=lid, tech_id=t)
                    validating.add(t)
                    free_engineers -= 2000
                    continue
            permit = not (validating or ready) or free_engineers >= 3350
            if line["paused"] == permit:
                self.order("industry", "set_line", line_id=lid, recipe=line["recipe"] if permit else None, mode="general")
            if not permit:
                continue
            free_engineers -= 3100
            if current and not res["projects"].get(current, {}).get("theory_complete"):
                if res["security"].get(lid) != "open":
                    self.order("research", "set_focus", line_id=lid, tech_id=current, sec_mode="open")
                continue
            for t in candidates:
                spec = self.tech[t]
                if t in taken or t in self.known or t in validating or res["projects"].get(t, {}).get("theory_complete"):
                    continue
                if set(spec["requires_all"]) <= self.known and (not spec["requires_any"] or self.known.intersection(spec["requires_any"])):
                    self.order("research", "set_focus", line_id=lid, tech_id=t, sec_mode="open")
                    taken.add(t)
                    break
        for j in res["validation"]:
            if j["active"]:
                spec = self.tiers[self.tech[j["tech_id"]]["tier"]]
                self.special_need[spec["validation_good"]] = spec["validation_amount"] * 1000 + 3000
        if research_lines:
            self.special_need["lab_supplies"] = max(self.special_need.get("lab_supplies", 0), 11000)

    def development(self, obs, hub):
        facilities = obs["facilities"]
        kinds = {l: f for f in facilities for l in f["line_ids"]}
        counts = Counter()
        for line in obs["lines"]:
            rid = line["recipe"]
            fac = kinds[line["id"]]
            default = self.quick_recipe.get(fac["facility_type"])
            if default == "P070" and fac["profile_id"] != "S1" and {"E02", "L01"} <= self.known:
                default = "P112"
            counts[rid or default] += 1
            if rid in self.recipes:
                self.export_goods.update(self.recipes[rid]["outputs"])
            if rid is None and default and line["slot_use"] == "unassigned" and not line["work_locked"] and not line["under_construction"]:
                spec = self.recipes[default]
                for g,q in spec["installed"].items():
                    self.special_need[g] = max(self.special_need.get(g, 0), int(number(q)*1000))
                if set(spec["requires_all"]) <= self.known and all(self.stock[g] >= number(q) * 1000 for g, q in spec["installed"].items()):
                    self.order("industry", "set_line", line_id=line["id"], recipe=default, mode="general")
        self.capital(obs, hub)
        if self.window - self.last_build < 4 or len(obs["work"]["jobs"]) >= 5:
            return
        houses = sum(f["facility_type"] == "housing" and f["commissioned"] for f in facilities)
        slots = 20 + 2 * houses - sum(f["facility_type"] != "housing" for f in facilities)
        pending = Counter(f["facility_type"] for f in facilities if not f["commissioned"])
        workers = hub["population_mU"] / 1000
        labs = 2 if "R02" not in self.known else min(5, max(2, int(hub["skills_mU"]["engineer"] / 4900)))
        hydro = {"E02", "L01"} <= self.known
        academy = any(s["kind"] == "academy" for s in obs["systems"])
        if academy and self.window >= self.training_after and not obs["governance"]["training"] and self.stock["lab_supplies"] >= 3000:
            skills = hub["skills_mU"]
            if skills["engineer"] < 34000 or skills["skilled_worker"] < 17000:
                track = "skilled_to_engineer" if skills["skilled_worker"] > 16000 else "general_to_skilled"
                self.order("governance", "academy_train", hub_id=self.home, track=track, trainees_mU=4000)
                self.training_after = self.window + 12
        if "R02" in self.known and not academy and any(l["slot_use"] == "unassigned" and not l["work_locked"] and
                kinds[l["id"]]["facility_type"] == "public" for l in obs["lines"]):
            self.order("industry", "install_system", hub_id=self.home, system_id="academy")
            return
        if {"I01","L01"} <= self.known:
            priority = ("water", "quartz", "coal", "iron_ore", "biomass", "copper_ore", "stone")
            mines = sorted((m for m in obs["mines"] if m["level"] == "G1" and not m["work_locked"] and
                            (m["remaining_mU"] > 100000 or m["renewable"])),
                           key=lambda m: priority.index(m["good"]) if m["good"] in priority else 1)
            if mines and self.stock["steel"] >= 9000 and self.stock["cement"] >= 9000 and self.stock["basic_parts"] >= 5500:
                self.order("industry", "upgrade_facility", facility_id=mines[0]["id"], target_profile="G2")
                self.last_build = self.window
                return
        needs = [
            ("实验室", "S1", counts["P075"] < labs),
            ("电站", "S1", not hydro and counts["P070"] < 7),
            ("电站", "S2", hydro and counts["P112"] < min(15, max(5, int(workers / 50)))),
            ("public", "S1", "R02" in self.known and not academy and not any(f["facility_type"] == "public" for f in facilities)),
            ("食品厂", "S1", counts["P031"] < min(62, workers * .022 + .7)),
            ("农场", "S1", self.arable and counts["P028"] < min(65, counts["P031"] * .99 + .3)),
            ("化工厂", "S1", counts["P007"] < min(17, max(3, ceil(workers / 92))) and self.stock["chemicals"] < 6000),
            ("轻工厂", "S1", counts["P032"] < min(23, workers * .010)),
            ("机械厂", "S1", counts["P011"] < 2),
            ("制药厂", "S2", {"A04", "L01"} <= self.known and counts["P033"] < workers * .005 + .2),
            ("材料厂", "S1", counts["P005"] < 2 and counts["P112"] >= 2),
            ("农场", "S1", self.arable and counts["P112"] >= 2 and counts["P028"] < workers * .029 + 2),
            ("食品厂", "S1", hydro and self.arable and self.stock["grain"] >= 32000 and counts["P031"] < workers * .023 + 5),
            ("冶金厂", "S1", counts["P001"] < min(7, 3 + workers // 330) and self.stock["iron_ore"] > 10000)]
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

    def capital(self, obs, hub):
        # Reinvest audited export surpluses in higher-capacity two-line plants.
        if "L01" not in self.known or self.cycle < 60:
            return
        plants = [f for f in obs["facilities"] if f["profile_id"] == "S4"]
        stock_keys = self.build_materials
        if plants:
            self.special_need["precision_parts"] = max(1300, len(plants)*330)
            self.special_need["automation_module"] = max(600, len(plants)*120)
        active_targets = {j["target_id"]: j for j in obs["work"]["jobs"] if j["kind"] == "upgrade_facility"}
        if self.investment and self.investment in active_targets:
            j = active_targets[self.investment]
            left = 1 - j["elapsed_ticks"] / j["duration_ticks"]
            for g in stock_keys:
                total = number(self.profiles["S4"]["build"][g]) * 1000
                # Materials are paid into the shell throughout the construction.
                self.special_need[g] = max(self.special_need.get(g, 0), int(total * left) + 500)
            return
        if self.horizon-self.cycle < 90:
            return
        capital_cash = obs["treasury_mU"] * obs["macroeconomy"]["exchange_ru_mU"]/1000 + self.ru
        candidates = [f for f in obs["facilities"] if f["facility_type"] in ("食品厂","电站","农场","轻工厂","制药厂","材料厂","机械厂","化工厂")
                      and f["commissioned"] and f["profile_id"] in ("S1","S2") and not f["work_locked"]]
        by_id = {f["id"]: f for f in candidates}
        if self.investment not in by_id:
            self.investment = None
        if not candidates or (not self.investment and (capital_cash < 92000000 or self.stock["basic_parts"] < 3300)):
            return
        if not self.investment:
            priority = ("电站","农场","化工厂","食品厂","制药厂","材料厂","轻工厂","机械厂")
            current = Counter(f["facility_type"] for f in plants)
            self.investment = min(candidates, key=lambda f: (current[f["facility_type"]] * 3 + priority.index(f["facility_type"]), f["id"]))["id"]
        costs = {g: int(number(q)*1000) for g,q in self.profiles["S4"]["build"].items()}
        for g,q in costs.items():
            self.special_need[g] = max(q + 500,self.special_need.get(g,0))
        if all(self.stock[g] >= q * .96 for g,q in costs.items()):
            self.order("industry", "upgrade_facility", facility_id=self.investment, target_profile="S4")
            self.last_build = self.window

    def grid(self, obs, hub):
        plants = [l for l in obs["lines"] if l.get("plant")]
        thermal = sorted((l for l in plants if l["recipe"] == "P070"), key=lambda l: l["id"])
        if self.window == 0:
            for i,l in enumerate(thermal):
                self.order("logistics", "plant_maintenance", facility_id=l["id"], shift_cycles=4*i)
        if self.window % 2:
            return
        hydraulic = sum(l["plant"]["generation_mU"] for l in plants if l["recipe"] == "P112")
        industry = sum(l["power_received_mU"] for l in obs["lines"] if l["recipe"] not in ("P070", "P112"))
        mine_load = sum(number(self.extraction[m["good"]]["power"]) * (160 if m["level"] == "G2" else 100)
                        for m in obs["mines"] if m["online"])
        demand = industry + mine_load + hub["population_mU"]*.002 + 120
        self.grid_history.append(max(0, demand - hydraulic*.88))
        if self.window % 8 or not thermal:
            return
        need = min(len(thermal), max(1, ceil((max(self.grid_history) + 180)/870)))
        if hub["satisfaction_mU"].get("electricity",1000) < 950:
            need = len(thermal)
        for i,line in enumerate(thermal):
            on = i < need
            if line["plant"]["online"] != on:
                self.order("industry","plant_toggle",facility_id=line["id"],online=on)

    def domestic(self, obs, hub):
        if self.window % 8:
            return
        gov = obs["governance"]
        available = hub["household_cash_mU"] / max(1000, hub["population_mU"])
        support = hub["support_mU"]
        # Circulate idle private savings, while preserving residents' food budget.
        if available > 260 and support >= 920:
            tax = 2000
        elif available > 160 and support >= 830:
            tax = 1000
        else:
            tax = 500
        if gov["nominal_tax_bp"] != tax and self.window:
            self.order("governance","fiscal_policy",tax_rate_bp=tax,welfare_budget_mU=1000000,maint_budget_mU=10**10)
        autonomy = 500 if support < 900 else (150 if gov["mobilized"] else 0)
        if gov["autonomy_mU"].get(hub["region_id"],0) != autonomy:
            self.order("governance","autonomy",region_id=hub["region_id"],autonomy_mU=autonomy)
        mobilize = gov["mobilized"]
        if support > 965 and gov["fatigue_mU"] < 350:
            mobilize = True
        elif support < 838 or gov["fatigue_mU"] > 850:
            mobilize = False
        if gov["mobilized"] != mobilize and self.window-self.mobilization_change >= 12:
            self.order("governance","mobilize",enabled=mobilize)
            self.mobilization_change = self.window

    def currency(self, obs, reserves):
        cash = obs["treasury_mU"]
        rate = obs["macroeconomy"]["exchange_ru_mU"]/1000
        self.exchange_history.append(rate)
        balance = cash * rate + reserves
        native_floor = min(balance*.55, max(13000000, obs["population_mU"]*50)) / rate
        foreign_floor = 38000000 if self.investment else 6500000
        if cash < native_floor * .55 and reserves > 5000000:
            amount = min(reserves*.75, max(1000000,(native_floor-cash)*rate))
            self.order("finance","fx",side="sell_ru",currency=self.owner,amount_mU=int(amount))
            return
        if reserves < foreign_floor and cash > native_floor+2000000:
            amount = min(cash-native_floor, (foreign_floor + 3000000-reserves)/rate)
            self.order("finance","fx",side="buy_ru",currency=self.owner,amount_mU=int(amount))
            return
        if len(self.exchange_history) < 16 or self.cycle % 2:
            return
        history = sorted(self.exchange_history)
        fair = history[len(history)//2]
        if rate > fair * 1.0065 and cash > native_floor + 5000000:
            amount = int(min(150000000, (cash-native_floor)*.68))
            self.order("finance","fx",side="buy_ru",currency=self.owner,amount_mU=amount)
        elif rate < fair * .9935 and reserves > foreign_floor + 5000000:
            amount = int(min(150000000, (reserves-foreign_floor)*.68))
            self.order("finance","fx",side="sell_ru",currency=self.owner,amount_mU=amount)

    def trade(self, obs, hub):
        if self.window % 2:
            return
        pool = obs["world_pool"]
        self.export_goods.update(m["good"] for m in obs["mines"])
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
        reserves = self.ru
        scarce = {"food": (pop * .073, pop * .23), "grain": (pop * .055, pop * .17),
                  "coal": (12000, 36000), "water": (12000, 41000), "biomass": (2000,7000),
                  "steel": (6500,20000), "basic_parts": (3100, 11500), "cement": (4200,21000)}
        if self.horizon - self.cycle < 50 or self.horizon < 80:
            scarce["medical_supplies"] = (pop * .0026, pop * .009)
            scarce["medicine"] = (pop * .01, pop * .032)
        reserve["medicine"] = max(reserve["medicine"], int(pop * .18))
        for g, qty in self.special_need.items():
            if g == "lab_supplies" and stock[g] >= qty*.68:
                continue
            scarce[g] = (qty, qty + (350 if g in self.build_materials else 1500))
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
                if good not in self.export_goods or good not in pool["sell_price_ru_mU"]:
                    continue
                q = min(40000, qty - reserve.get(good, 0))
                if good in self.whole:
                    q -= q % 1000
                q = q // 250 * 250
                if q >= (750 if self.window < 24 else 2400):
                    self.order("trade", "pool_sell", hub_id=self.home, good=good, qty_mU=q)
        self.currency(obs, reserves)

    def decide(self, obs):
        self.window = obs["window"]
        self.cycle = self.window // 2
        self.ru = sum(q for a,c,q in obs["cash_accounts"] if (a,c) == ("reserves","RU"))
        self.orders = []
        self.stock = Counter({g: q for h, b, g, q in obs["inventory"] if h == self.home and b == "available"})
        self.known = set(obs["research"]["known"])
        self.special_need = {}
        hub = next(h for h in obs["hubs"] if h["id"] == self.home)
        if not self.settings_done:
            self.order("governance", "fiscal_policy", tax_rate_bp=500,
                       welfare_budget_mU=1000000, maint_budget_mU=10**10)
            for company in obs["corporate_finance"]["payout_policies"]:
                self.order("finance", "dividend", company=company, payout_mU=950)
            self.settings_done = True
        self.domestic(obs, hub)
        self.grid(obs, hub)
        self.research(obs)
        self.development(obs, hub)
        self.trade(obs, hub)
        return self.orders[:256]
