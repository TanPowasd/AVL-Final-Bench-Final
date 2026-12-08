"""Public-market pricing, physical capacity and renewable cloud leases."""

import math
from functools import lru_cache

from science import clip


@lru_cache(maxsize=8192)
def checkpoint_plan(cards, spot_percent):
    # A checkpoint commits a block only after k successful advances. Failed
    # attempts discard the unfinished block and incur a two-hour restart.
    fail = min(.65, cards / 50000.)
    p = max(.00005, 1 - (1 - fail) * (1 - spot_percent / 100.))
    ideal = max(1, round(math.sqrt(.4 / p)))
    best_k, best_rate = ideal, 0.
    for k in range(max(1, ideal - 1), ideal + 3):
        log_success = k * math.log1p(-p)
        rate = (k - .20) * p * math.exp(log_success) / -math.expm1(log_success)
        rate /= 1 + 2 * fail + spot_percent / 100.
        if rate > best_rate:
            best_k, best_rate = k, rate
    return best_k, best_rate


class Market:
    def __init__(self, init):
        self.lab = "AB"[init["seat"]]
        self.other = "BA"[init["seat"]]
        self.end = init["ticks"]
        self.g = {x["model"]: x for x in init["gpus"]}
        self.regions = init["regions"]
        self.models = {m["id"]: dict(m) for m in init["models"]}
        self.last_price = {}
        self.flag = None
        self.q = 5.
        self.heat = 1.
        self.shares = {}
        self.my = {}
        self.rival_discount = .86
        self.rival_equity = 1.
        self.last_utility = None
        self.own = {}
        self.leases = {}
        self.others_rented = {}
        self.sold_out = {}
        self.requests = {}
        self.last_serve = None
        self.raised = set()
        self.peak_revenue = 0.
        self.recent_revenue = 0.
        self.revenues = [0.] * 2190
        self.quarter_revenue = 0.
        self.batch_base = 420.
        self.interruptible = {}

    def power(self, m):
        return self.g[m]["power"]

    def observe(self, o):
        t = o["t"]
        self.own = {m: row[0] for m, row in o["gpu"].items()}
        self.leases = {i: lease for i, lease in self.leases.items() if lease[3] > t}
        for res in o.get("res", ()):
            if res["act"] == "rent":
                if res["ok"]:
                    m, kind = res["model"], res["kind"]
                    n, duration = self.requests.get((m, kind), (res["n"], 420))
                    self.leases[res["id"]] = (m, kind, res["n"], t + duration)
                    if res["n"] + 2 < n:
                        self.sold_out[m] = t + 24
                else:
                    for m, _ in self.requests:
                        self.sold_out[m] = t + 48
        self.requests = {}
        if "wk" in o:
            w = o["wk"]
            self.heat, self.q, self.my = w["heat"], w["demand"], w["my"]
            self.shares = w["shares"]
            self.models = {m["id"]: dict(m) for m in w["models"]}
            npc, enemy = self.competitors()
            npc_share = sum(s for lab, s in self.shares.items() if lab not in ("A", "B"))
            if enemy and npc_share > .02:
                observed = self.shares.get(self.other, 0.) / npc_share * npc / enemy[0]
                self.rival_discount = clip(.35 * self.rival_discount + .65 * observed, .025, 1.)
        for ev in o.get("ev", ()):
            ty = ev["type"]
            if ty == "preempted":
                self.leases.pop(ev["rent_id"], None)
            if ty in ("release", "open_source"):
                m = ev["model"]
                self.models[m["id"]] = dict(m)
            if ty == "audit_fail" and ev["model"] in self.models:
                self.models[ev["model"]]["pub"] = ev["pub"]
            if ty == "raise" and ev["lab"] == self.other:
                self.rival_equity *= ev["valuation"] / max(.01, ev["valuation"] + ev["amount"])
        if "rent" in o:
            for m, price in o["rent"].items():
                g = self.g[m]
                total = (price * 8000 / g["price"] - 1) / 2
                own_count = sum(v[2] for v in self.leases.values() if v[0] == m)
                other = (total - self.background()) * 2 * g["supply_q"] - own_count
                self.others_rented[m] = max(0., other)
        self.peak_revenue = max(self.peak_revenue * .99985, o["api"][2])
        self.recent_revenue += (o["api"][2] - self.recent_revenue) / 260.
        slot = t % 2190
        self.quarter_revenue += o["api"][2] - self.revenues[slot]
        self.revenues[slot] = o["api"][2]

    def background(self):
        return clip(.3 + .6 * (self.heat - .75), .15, .85)

    def competitors(self):
        best = {}
        for m in self.models.values():
            owner = m["owner"]
            if owner == self.lab or (owner == self.other and m["pub"] < .15):
                continue
            strength = math.exp(6 * m["pub"]) / max(1., m["price"]) ** 1.5
            if owner not in best or strength > best[owner][0]:
                best[owner] = (strength, m["price"])
        return sum(x[0] for k, x in best.items() if k != self.other), best.get(self.other)

    def price(self, o, act, known, infer):
        t = o["t"]
        candidates = [m for m in self.models.values() if m["owner"] == self.lab and
                      (m["pub"] - known.get(m["id"], .05) >= .146 or m["id"] == self.flag)]
        if not candidates:
            return
        npc, enemy = self.competitors()
        rival = enemy[0] * self.rival_discount if enemy else 0.
        rivals = max(.001, npc + rival)
        # Each customer retained also reduces the other player's expected profit.
        relative_equity = min(1.8, self.rival_equity / max(.15, o["eq"]))
        harm = (enemy[1] * rival / rivals if enemy else 0.) * relative_equity * (.46 if t < 7000 else .91)
        raw = sum(self.power(m) * n for m, n in self.own.items()) * .98
        year = 8760
        active = [m for m in self.g if self.g[m]["launch_q"] * 2190 <= t]
        latest = active[-1]
        marginal = self.g[latest]["price"] * (1 + 2 * (self.background() + .15)) / (8000 * self.power(latest))
        energy = self.regions[0]["price"] * (1 + .12 * t / year) * .00055
        best_score = -1e50
        best_model, best_price = candidates[0], 5.
        for model in candidates:
            weight = math.exp(6 * model["pub"] + o["rep"])
            per = 25 * model["N"] * infer
            for j in range(95):
                p = min(100., 1.05 ** j)
                share = weight / (weight + rivals * p ** 1.5)
                need = share * self.q * per
                running_cost = energy * need + max(0., need - raw) * marginal
                score = (p + harm) * share - running_cost * 1000 / self.q
                if model["id"] == self.flag:
                    score *= 1.0005
                if score > best_score:
                    best_score, best_model, best_price = score, model, p
        # Keep customer utility within the published weekly repricing margin.
        if self.last_utility is not None:
            best_price = min(best_price, 1.43 * math.exp((6 * best_model["pub"] - self.last_utility) / 1.5))
        best_price = round(clip(best_price, 1., 100.), 3)
        if best_model["id"] == self.flag:
            current = best_model["price"]
            if .91 < best_price / current < 1.10:
                best_price = current
            else:
                best_price = round(current ** .30 * best_price ** .70, 3)
        day = (t + 1) // 24
        for m in candidates:
            price = best_price if m is best_model else 100.
            if abs(m["price"] - price) > .015 and self.last_price.get(m["id"]) != day:
                act.setdefault("price", []).append({"model": m["id"], "value": price})
                self.last_price[m["id"]] = day
                m["price"] = price
        actual = max(candidates, key=lambda m: 6 * m["pub"] - 1.5 * math.log(max(1., m["price"])))
        self.flag = actual["id"]
        self.last_utility = 6 * actual["pub"] - 1.5 * math.log(max(1., actual["price"]))

    def buy(self, o, act, next_n):
        t, cash = o["t"], o["cash"]
        if t > self.end - 1850 or self.end < 2800:
            return
        w = o["wk"]
        installed = {m: sum(s["cards"].get(m, 0) for s in self.my["sites"])
                     + o["gpu"].get(m, [0, 0, 0])[2] for m in self.g}
        for _, m, n in self.my["deliv"]:
            installed[m] += n
        raw = sum(self.power(m) * n for m, n in installed.items())
        share = clip(self.my["share"] + .045, .34, .66)
        service_raw = 15 * next_n * (self.q * 1.22) * share * 1.12
        if t < 2100:
            desired = 1024
        elif t < 4350:
            desired = min(4600, max(2800, service_raw))
        elif t < 6500:
            desired = max(service_raw, 5900)
        elif t < 12850:
            desired = max(service_raw, min(27000, 8700 + max(0., cash - 80) * 34))
        else:
            desired = max(service_raw, min(64000, 17800 + max(0., cash - 120) * 34))
        # Purchase capital-intensive cards when recurring API earnings make
        # equity relatively inexpensive. Bound dilution across the whole game.
        qtr = (t + 1) // 2190
        leaders = {lab: max((m["pub"] for m in self.models.values() if m["owner"] == lab), default=0.)
                   for lab in (self.lab, self.other)}
        competition = (clip((leaders[self.other] - max(.40, leaders[self.lab] - .19)) / .14, 0., 1.) *
                       clip(self.shares.get(self.other, 0.) / .15, 0., 1.))
        floor = .973 - .059 * competition
        treasury = 205 if t < 6500 else 340 if t < 12850 else 520
        if (t >= 5000 - 1400 * competition and t < self.end - 4750 and o["eq"] > floor + .006 and
                qtr not in self.raised and raw < desired * .91 and cash < treasury * .62 and
                self.quarter_revenue > 82 - 40 * competition):
            amount = min(treasury - cash, self.quarter_revenue * .86,
                         self.quarter_revenue * 20 * max(0, o["eq"] / floor - 1))
            if amount > 40:
                act["raise"] = [{"amount": round(amount, 2)}]
                self.raised.add(qtr)
        best_m = max((m for m, x in w["offer"].items() if x["lots"] > 0 and (not x["early"] or
                      "early_supply" in self.my["tech"])), key=self.power, default="G1")
        offer = w["offer"].get(best_m)
        if not offer or raw + .20 * 256 * self.power(best_m) >= desired:
            return
        reserve_cash = 96 if t < 2300 else (52 if t < 5200 else 60 + 30 * min(1, t / 15000))
        # Compare the long-run ownership cost with renting the same generation.
        bid = offer["reserve"] * (1.82 if t < 6500 else 1.96)
        # The bid ceiling reflects the value of scarce capacity to this lab.
        bid *= 1 + competition * (.15 * max(0., 1 - raw / desired) + .05 * min(1., cash / 350))
        lots = min(offer["lots"], math.ceil((desired - raw) / (256 * self.power(best_m))),
                   int(max(0., cash - reserve_cash) / (bid * 256)))
        capacity = sum(s["mw"] + s["pend_mw"] for s in self.my["sites"])
        pue = 1.15 if "cooling" in self.my["tech"] else 1.30
        use = sum(n * self.g[m]["kw"] * pue / 1000 for m, n in installed.items())
        mw = self.g[best_m]["kw"] * pue / 1000
        expansion = use + mw * min((desired - raw) / self.power(best_m), 2000) * 1.12 - capacity
        if expansion > -.15 and cash > reserve_cash + 20 and t < self.end - 2700:
            site = self.my["sites"][0]
            room = self.regions[0]["cap_mw"] - site["mw"] - site["pend_mw"]
            if room > .15:
                add = round(min(room, max(2.5, expansion + 1.5)), 2)
                act["expand_site"] = [{"site": 0, "mw": add}]
            elif len(self.my["sites"]) < 8:
                region = min(self.regions, key=lambda r: r["build_cost"] / r["cap_mw"] +
                             600 * r["price"] + .025 * r["build_weeks"])
                if cash > reserve_cash + region["build_cost"] + bid * 256:
                    act["build_site"] = [{"region": region["id"]}]
        if lots > 0 and (use < capacity + .5 or "expand_site" in act or "build_site" in act):
            act["bid_gpu"] = [{"model": best_m, "lots": lots, "price": round(bid, 6)}]

    def fleet(self, o, act, infer, train, control):
        t, cash = o["t"], o["cash"]
        models = [m for m in self.g if self.g[m]["launch_q"] * 2190 <= t + 1]
        latest = models[-1]
        model = self.models.get(self.flag)
        demand = o["api"][0]
        per = (25 * model["N"] * infer) if model else 0.
        need = demand * per * 1.018
        stable = {m: self.own.get(m, 0) for m in models}
        spots = {}
        for i, (m, kind, n, _) in self.leases.items():
            if kind == "ondemand":
                stable[m] += n
            else:
                spots[m] = (i, n)
        bg = self.background()
        sustained = min(self.peak_revenue * .87, 1.22 * self.recent_revenue)
        revenue = max(sustained, o["api"][2])
        # Fund R&D from current receipts plus a fraction of available cash.
        bridge = 2100 <= t < 7000 and (not model or model["pub"] < .64)
        if t < 4350 or bridge:
            horizon = 1710 if bridge else 2600
            funds = max(0., revenue * (.98 if bridge else .84) + (cash - 11) / horizon)
        else:
            share_for_training = .46 if t < 17500 else .58
            funds = max(0., revenue * share_for_training + (cash - 64) / 6600)
        if self.end < 6500:
            funds += max(0., cash - 12) / max(500, self.end - t)
        lease_spend = 0.
        for m in models:
            lease_spend += (stable[m] - self.own.get(m, 0)) * self.g[m]["price"] / 8000 * (1 + 2 * bg + .45)
        funds = max(0., funds - lease_spend)
        stable_raw = sum(self.power(m) * n for m, n in stable.items())
        deficit = need * 1.025 - stable_raw

        def request(m, kind, n, duration):
            pool = 2 * self.g[m]["supply_q"]
            booked = sum(v[2] for v in self.leases.values() if v[0] == m)
            booked += sum(v[0] for key, v in self.requests.items() if key[0] == m)
            room = int(pool * (1 - bg) - self.others_rented.get(m, 0) - booked - 30)
            n = min(int(n), room)
            if n <= 0 or self.sold_out.get(m, -1) > t:
                return 0
            act.setdefault("rent", []).append(dict(model=m, kind=kind, n=n, ticks=duration))
            self.requests[m, kind] = (n, duration)
            return n

        if deficit > max(8., .008 * need) and cash > -5:
            for m in reversed(models):
                g = self.g[m]
                n = request(m, "ondemand", math.ceil((deficit + max(.065 * need, 64)) / g["power"]), 415)
                stable[m] += n
                deficit -= n * g["power"]
                if deficit <= 0:
                    break
        # The newest GPU usually yields the most training per rented card.
        wanted = {}
        if train and cash > -3:
            available = stable.copy()
            served = need
            for m in models:
                n = min(available[m], max(0, math.ceil(served / self.power(m))))
                available[m] -= n
                served -= n * self.power(m)
            active = [row[2] for row in o["runs"] if row[0].startswith("series-") and row[1] == "running"]
            jobs = max(1, min(2, len(active)))
            trained = sum(active) / jobs if active else 10.
            def throughput():
                # Independent training jobs can use smaller, more efficient
                # batches. Estimate their combined capacity before buying time.
                cards = available if jobs == 1 else {m: n // 2 for m, n in available.items()}
                return jobs * self.workers(cards, trained)[2]

            self.interruptible = {}
            base_speed = throughput()
            for m in reversed(models):
                if m != latest and (m != models[-2] or funds < .008):
                    break
                g = self.g[m]
                pool = 2 * g["supply_q"]
                room = pool * (1 - bg) - self.others_rented.get(m, 0) - (stable[m] - self.own.get(m, 0))
                kept = spots[m][1] if m in spots else 0
                max_cards = min((5300, 4900, 4300, 3800, 3000)[models.index(m)],
                                pool * (1 - bg) * .89, max(kept, room - 30))
                if self.sold_out.get(m, -1) > t:
                    max_cards = min(max_cards, kept)
                if m != latest:
                    max_cards = min(max_cards, 2100)
                price = .4 * g["price"] / 8000 * (1 + 2 * min(1., bg + max_cards / pool))
                limit = max(0, int(min(max_cards, funds / price)))
                if limit < 90:
                    continue
                stable_free = available[m]
                if stable_free:
                    self.interruptible[m] = round(100 * (.02 + .08 * min(1., bg + limit / pool)))
                best_value, count, best_speed = base_speed, 0, base_speed
                # Require a return on the money even if a budget is available.
                # An older generation has a higher price per unit of throughput.
                cost = (.26 if t > 4600 else .14) * self.power(latest) / self.g[latest]["price"] * g["price"]
                for offer_n in (limit // 2, limit):
                    available[m] = stable_free + offer_n
                    speed = throughput()
                    value = speed - cost * offer_n
                    if value > best_value:
                        best_value, count, best_speed = value, offer_n, speed
                available[m] = stable_free + count
                if count >= 90:
                    base_speed = best_speed
                    wanted[m] = count
                    funds -= count * price
                else:
                    available[m] = stable_free
                    self.interruptible.pop(m, None)
        for m, (i, n) in list(spots.items()):
            target = wanted.get(m, 0)
            if target == 0 or (control and (n > 1.6 * target + 150 or target > n * 1.8 + 300)):
                act.setdefault("end_rent", []).append(i)
                self.leases.pop(i, None)
                spots.pop(m)
                wanted.pop(m, None)
        for m, n in wanted.items():
            if m not in spots:
                added = request(m, "spot", n, 2 * 2190)
                if added:
                    spots[m] = (0, added)

        free = {m: stable[m] + spots.get(m, (0, 0))[1] for m in models}
        serve = {}
        remaining = need
        # Secure the service with dependable cards before assigning spot compute.
        serving_order = models if train else sorted(models, key=lambda m:
            ((stable[m] - self.own.get(m, 0)) / max(1, stable[m]) * self.g[m]["price"] / 8000 * (1 + 2 * bg) +
             self.g[m]["kw"] * .000001) / self.power(m))
        for allocation in (stable, {m: spots.get(m, (0, 0))[1] for m in models}):
            for m in serving_order:
                if remaining <= 0:
                    break
                n = min(allocation[m], math.ceil(remaining / self.power(m)))
                if n:
                    serve[m] = serve.get(m, 0) + n
                    remaining -= n * self.power(m)
                    free[m] -= n
        if serve != self.last_serve:
            act["serve"] = [{"gpus": serve}] if serve else []
            self.last_serve = serve
        self.interruptible = {m: round(100 * (.02 + .08 * min(1., bg + n / (2 * self.g[m]["supply_q"]))))
                              for m, (_, n) in spots.items() if stable[m] > serve.get(m, 0)}
        return free

    def workers(self, free, trained):
        # A slow generation can reduce total progress by raising the failure
        # probability and the batch size of a cluster of faster GPUs.
        batch_limit = self.batch_base * (1 + trained / 50) ** .4
        req, top, num, raw = {}, -1., 0, 0.
        risk = 0
        for m in reversed(free):
            available = free[m]
            if not available:
                continue
            old_num, old_raw = num, raw
            best_n = 0
            for take in {available, min(available, max(0, int(2 * batch_limit - num))),
                         min(available, 768), min(available, 2200)}:
                n = old_num + take
                if n <= 0:
                    continue
                gh = old_raw + take * self.power(m)
                next_risk = min(20, risk + (self.interruptible.get(m, 0) if take else 0))
                eff = (.5 + .5 * min(1., 2 * batch_limit / n)) * checkpoint_plan(n, next_risk)[1]
                if gh * eff > top:
                    top, best_n = gh * eff, take
            if best_n:
                req[m] = best_n
                num += best_n
                raw += best_n * self.power(m)
                risk = min(20, risk + self.interruptible.get(m, 0))
        return req, num, max(0., top)

    def split_workers(self, free, d1, d2, pace):
        # Concurrent jobs have independent checkpoint clocks and failure risks.
        # Give the commercial run enough throughput to meet its launch date.
        total = sum(self.power(m) * n for m, n in free.items())
        full_speed = self.workers(free, d1)[2]
        needed = clip(pace, .26 * full_speed, .77 * full_speed)
        best = None
        for f in (.25, .40, .55, .70):
            for economic_order in (list(free), list(reversed(free)), None):
                if economic_order is None:
                    limits = {m: int(f * n) for m, n in free.items()}
                else:
                    limits = dict.fromkeys(free, 0)
                    required = f * total
                    for m in economic_order:
                        n = min(free[m], max(0, round(required / self.power(m))))
                        limits[m] = n
                        required -= n * self.power(m)
                a, na, sa = self.workers(limits, d1)
                b, nb, sb = self.workers({m: n - a.get(m, 0) for m, n in free.items()}, d2)
                score = sa + sb - 2.2 * max(0, needed - sa) - .63 * max(0, sa - needed)
                if best is None or score > best[0]:
                    best = (score, a, na, b, nb)
        return best[1:]
