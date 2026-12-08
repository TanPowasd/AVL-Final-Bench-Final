"""Frontier Lab strategy. The only runtime input is the game's JSON protocol."""

import json
import math
import sys

from market import Market, checkpoint_plan
from science import DOMAINS, Science, clip


RESEARCH = ("algo_eff_1", "algo_eff_2", "synth", "infer_opt_1", "filter:code",
            "infer_opt_2", "algo_eff_3", "filter:multiling", "filter:books",
            "filter:web", "filter:math", "filter:dialog", "filter:science",
            "cooling", "curriculum", "stable", "early_supply")
NOMINAL = ((0, 2320.), (2190, 5900.), (6570, 14600.), (13140, 33200.), (21900, 59500.))


def expected_work(begin, end):
    return sum(rate * max(0, min(end, NOMINAL[i + 1][0] if i + 1 < len(NOMINAL) else end)
                          - max(begin, a)) for i, (a, rate) in enumerate(NOMINAL))


def ctl(act, name, op, arg=None):
    item = {"name": name, "op": op}
    if arg is not None:
        item["arg"] = arg
    act.setdefault("run_ctl", []).append(item)


class Lab:
    def __init__(self, init):
        self.market = Market(init)
        self.sci = Science(init)
        self.end = init["ticks"]
        final = max(1, self.end - max(102, min(2260, int(self.end * .09))))
        self.deadlines = [v for v in (1050, 4370, 9400, 16600) if v < final - 1250] + [final]
        self.plans = {}
        self.index = -1
        self.active = None
        self.waiting = None
        self.parallel = None
        self.tech = set()
        self.researching = None
        self.known_cont = {}
        self.sent = []
        self.announced = {}
        self.best_seen = 0.
        self.best_sent = 0.
        self.estimated = False
        self.domain_phase = -1
        self.deals = {}
        self.last_synth = -100
        self.last_distill = -100
        self.last_gpu = {}
        self.last_split = None
        self.restarts = {}
        self.batches = {}

    def research(self, o, act):
        tech = next((k for k in RESEARCH if k not in self.tech), None)
        if tech != self.researching:
            self.researching = tech
            if tech:
                act["research"] = [{"tech": tech, "share": 1.}]
        w = o.get("wk")
        if not w:
            return
        staff = w["my"]["staff"]
        if tech is None:
            if staff:
                act["fire"] = [s[0] for s in staff]
            return
        if "early_supply" not in self.tech and o["cash"] > 32:
            useful = sorted(w["talent"], key=lambda x: -(.65 * x["lo"] + .35 * x["hi"]) /
                            max(.00001, x["ask"]))
            t = o["t"]
            target = 106 if t < 1900 else 58 if t < 4200 else 35
            count = min(len(useful), max(0, target - len(staff)))
            if count > 0:
                # Scarce talent is worth a premium while a key research
                # milestone is waiting. Revise offers when hiring falls behind.
                shortage = max(0., 1 - len(staff) / max(38., min(100., 18 + t / 12)))
                premium = 1.10 + .24 * shortage
                act["hire"] = [{"cand": x["id"], "salary": round(x["ask"] *
                                (premium + .025 * x["lo"] + min(.025, o["cash"] / 12000)), 7)}
                               for x in useful[:count]]
                if t < 1800 and len(staff) < min(64, 24 + t // 15) and o["cash"] > 45:
                    act["poach"] = [{"target": "N1" if j % 2 == 0 else "N2",
                                     "salary": .00051 + .00003 * shortage}
                                    for j in range(min(5, target - len(staff)))]

    def data(self, o, act):
        t, cash = o["t"], o["cash"]
        s = self.sci
        if "wk" in o:
            w = o["wk"]
            for result in w["deal_results"]:
                purchase = self.deals.pop(result["deal"], None)
                if purchase and result.get("winner") == self.market.lab:
                    j = DOMAINS.index(purchase["domain"])
                    extra = purchase["tokens_b"]
                    s.q[j] = (s.q[j] * s.u[j] + clip(purchase["q_hint"], .6, 1.5) * extra) / (s.u[j] + extra)
                    fresh = .02 if "filter:" + purchase["domain"] in self.tech else .04
                    s.c[j] = (s.c[j] * s.u[j] + extra * fresh) / (s.u[j] + extra)
            for j, d in enumerate(DOMAINS):
                s.u[j] = w["my"]["data"][d]
            if t > 2150 and cash > 58 and t < self.end - 2600 and w["deals"]:
                run = self.plans.get(self.parallel or self.active)
                horizon_d = clip(1.5 * run["target"] if run else 6500., 5200., 19500.)
                base_mix = s.mix(horizon_d)
                budget = .21 * (cash - 42)
                for deal in w["deals"]:
                    worth = s.data_value(deal, horizon_d, base_mix, self.market.quarter_revenue)
                    reserve = deal["reserve"]
                    price = min(.80 * worth, budget, reserve * min(2.55, 1.10 + .27 * worth / reserve))
                    if price >= reserve:
                        act.setdefault("bid_data", []).append({"deal": deal["id"], "price": round(price, 4)})
                        self.deals[deal["id"]] = deal
                        budget -= price
        if t - self.last_distill >= 168 and cash > 12 and t < self.end - 100:
            teachers = [m for m in self.market.models.values() if m["owner"] in ("OPEN", "N1", "N2")]
            ideal = 130 if t < 2500 else 420 if t < 8000 else 1400
            if teachers and s.u[-1] < ideal * .84:
                teacher = max(teachers, key=lambda m: m["pub"] + (.23 if m["owner"] == "OPEN" else 0.))
                bought = min(ideal - s.u[-1], (cash - 10) * .09 * 1000 / max(1., teacher["price"]))
                if bought > 1:
                    act["distill"] = [{"model": teacher["id"], "tokens_b": bought}]
                    s.q[-1] = (s.u[-1] * s.q[-1] + bought * (.5 + .8 * teacher["pub"])) / (s.u[-1] + bought)
                    s.u[-1] += bought
                    self.last_distill = t
        if "synth" in self.tech and t - self.last_synth >= 180 and cash > 39 and t < self.end - 400:
            own = [m for m in self.market.models.values() if m["owner"] == self.market.lab]
            if own:
                best = max(own, key=lambda m: m["pub"] - self.known_cont.get(m["id"], .05))
                largest_n = max(m["N"] for m in own)
                st = self.plans.get(self.active)
                average_d = st["target"] if st else 2500.
                if t < 4350:
                    ideal = clip(average_d * .14, 260., 655.)
                else:
                    ideal = clip(average_d * .26, 550., 3500.)
                # Bound using the maximum on-demand price and any possible teacher.
                unit = 100 * largest_n * .05 / 8000 * 3
                bought = min(ideal - s.u[7], max(0., cash - (47 if t < 4350 else 35)) * .14 / unit)
                if bought > 15:
                    act["synth"] = [{"tokens_b": round(bought, 2)}]
                    s.q[7] = (s.u[7] * s.q[7] + bought * (.6 + .6 * max(.02, best["pub"] - .04))) / (s.u[7] + bought)
                    self.last_synth = t

    def algo(self):
        return (1., 1.15, 1.30, 1.50)[sum("algo_eff_" + str(i) in self.tech for i in (1, 2, 3))]

    def plan(self, k, begin, o, act, ahead=False):
        deadline = self.deadlines[k]
        work = max(6500., expected_work(begin, deadline))
        previous = self.plans.get("series-" + str(k))
        if previous and k >= 1:
            work *= clip(.40 + .54 * previous["rate"], .56, 1.10)
        companion = k == 3 and len(self.deadlines) == 5
        if companion:
            work *= .59
        if k == 1 and len(self.deadlines) >= 3:
            work = min(work, 18.4e6)
        if k >= 2 and o["cash"] < 80:
            work *= .88
        saved_u = self.sci.u[7]
        if k == 1 and ("synth" in self.tech or len(self.tech) >= 2) and o["cash"] > 25:
            self.sci.u[7] = max(saved_u, min(650., 5 * o["cash"]))
        design_stage = min(k, 2) if k + 1 < len(self.deadlines) else min(k, 3)
        n, d, mix = self.sci.size(work, self.algo(), design_stage)
        self.sci.u[7] = saved_u
        name = "series-" + str(k + 1)
        st = dict(name=name, n=n, target=d, mix=mix, original=d, algo=self.algo(), start=begin,
                  goal=deadline, last_t=begin, last_d=0., rate=.54 if companion else .84,
                  companion=companion, locked=False, last_pub=-9999,
                  used=[0.] * 9, seen_d=0., contamination=0.)
        self.plans[name] = st
        cfg = dict(name=name, params_b=n, tokens_b=d, lr=self.sci.eta * n ** -.3,
                   mix={key: v for key, v in zip(DOMAINS, mix) if v},
                   sched="wsd", batch=1300, ckpt_every=1, paused=ahead)
        act.setdefault("run", []).append(cfg)
        if ahead and work > 19.7e6:
            act.setdefault("audit_request", []).append({"run": name})
        return name

    def projection(self, st, d):
        f = d / st["target"]
        bonus = .03 * clip((f - .85) / .15, 0., 1.)
        mix = [v / st["seen_d"] for v in st["used"]] if st["seen_d"] > 0. else st["mix"]
        return self.sci.estimate(st["n"], d, mix, st["algo"], bonus)

    def publish(self, o, act, name, d, ckpt, final=False):
        st = self.plans[name]
        pred = self.projection(st, d)
        cont = st["contamination"] / max(.001, st["seen_d"])
        if not final:
            delta = .105 if self.index < 2 else .035
            if pred < max(.245, self.best_seen + delta, self.best_sent + delta) or o["t"] - st["last_pub"] < 490:
                return
        st["last_pub"] = o["t"]
        self.best_sent = max(self.best_sent, pred)
        # Start near an equilibrium price, then use the public score on launch.
        npc, enemy = self.market.competitors()
        other = npc + (enemy[0] * self.market.rival_discount if enemy else 0.)
        price = clip((2 * math.exp(6 * (pred + cont) + o["rep"]) / max(.05, other)) ** (2 / 3), 1., 100.)
        act.setdefault("release", []).append({"run": name, "ckpt": ckpt, "price": round(price, 3)})
        self.sent.append((name, pred, cont))

    def move_target(self, o, act, st, row):
        t, d, target = o["t"], row[2], row[3]
        if d >= target * .8495:
            st["locked"] = True
        if t - st["last_t"] < 168 or t < st["start"] + 160 or row[1] != "running":
            return
        gained = max(0., d - st["last_d"]) * st["n"] * 300
        expected = max(1., expected_work(st["last_t"], t))
        st["rate"] = clip(.50 * st["rate"] + .50 * gained / expected, .17, 2.6)
        st["last_t"], st["last_d"] = t, d
        if st["locked"] or d / target > .835:
            return
        left = max(0, st["goal"] - t)
        # Faraway GPU launches have different speed and supply. Shrink the
        # current rate estimate toward the prior for those later generations.
        current_rate = next(rate for start, rate in reversed(NOMINAL) if t >= start)
        near = min(expected_work(t, st["goal"]), left * current_rate)
        far = max(0., expected_work(t, st["goal"]) - near)
        future_rate = (.45 if st["companion"] else .72) + .24 * st["rate"]
        extra = (near * st["rate"] + far * future_rate) / (300 * st["n"])
        proposed = d + .975 * extra
        floor = .53 if self.index < 2 else .33
        proposed = clip(proposed, max(d * 1.19, st["original"] * floor), st["original"] * 1.75)
        if self.index == 1 and len(self.deadlines) >= 3:
            proposed = min(proposed, 19.3e6 / (300 * st["n"]))
        if proposed > d + .02 and abs(proposed / target - 1) > .055:
            ctl(act, st["name"], "set_tokens", round(proposed, 4))
            st["target"] = round(proposed, 4)

    def feedback(self, o, act, rows):
        for res in o.get("res", ()):
            if res["act"] == "release" and res["ok"] and self.sent:
                self.announced[res["model"]] = self.sent.pop(0)
        for ev in o.get("ev", ()):
            ty = ev["type"]
            name = ev.get("run")
            if ty == "tech":
                k = ev["tech"]
                self.tech.add(k)
                if k.startswith("filter:"):
                    j = DOMAINS.index(k[7:])
                    self.sci.base_q[j] = ev["q"]
                    base_ratio = min(1., self.sci.base_u[j] / max(.1, self.sci.u[j]))
                    self.sci.q[j] = ev["q"] * base_ratio + self.sci.q[j] * (1 - base_ratio)
                    self.sci.c[j] = ev["c"] * base_ratio + .02 * (1 - base_ratio)
                    self.sci.recalibrate()
            elif ty == "release" and ev["model"]["id"] in self.announced:
                m = ev["model"]
                _, pred, cont = self.announced[m["id"]]
                self.known_cont[m["id"]] = cont
                c = clip(m["pub"] - cont, .005, .994)
                self.best_seen = max(self.best_seen, c)
                if .035 < pred < .985:
                    err = math.log(c / (1 - c)) - math.log(pred / (1 - pred))
                    self.sci.offset = clip(self.sci.offset + clip(err * .5, -.50, .50), -1.5, 1.5)
                self.best_sent = self.best_seen
            elif ty == "audit_fail" and ev["lab"] == self.market.lab:
                self.known_cont[ev["model"]] = 0.
            elif ty == "done":
                if name in self.sci.probes:
                    self.sci.measure[name] = ev["loss"]
                elif name.startswith("domain-"):
                    self.sci.domain_losses[name] = ev["loss"]
                elif name in self.plans:
                    self.publish(o, act, name, rows[name][2], ev["ckpt"], True)
                    self.plans[name]["done"] = True
                    if self.active == name:
                        self.active = None
            elif ty == "slow_node" and name in rows and rows[name][1] == "running":
                ctl(act, name, "diagnose")
            elif ty in ("spike", "diverged") and name in self.plans and name in rows and rows[name][1] != "done":
                if rows[name][6]:
                    ctl(act, name, "rollback")
                else:
                    ctl(act, name, "ckpt")
                    ctl(act, name, "rollback")
                if ty == "diverged":
                    st = self.plans[name]
                    ctl(act, name, "set_lr", self.sci.eta * .965 * st["n"] ** -.3)

    def assign(self, act, name, row, req, count, t):
        old = self.last_gpu.get(name)
        refresh = old is None or set(old) != set(req) or any(
            abs(old.get(m, 0) - n) > max(5, n * .025) for m, n in req.items())
        if refresh or t % 24 == 0:
            ctl(act, name, "set_gpus", req)
            if count > 0:
                batch = max(1, (count + 1) // 2)
                ctl(act, name, "set_batch", batch)
                self.batches[name] = batch
                spot = min(20, sum(self.market.interruptible.get(m, 0) for m in req))
                ck = 1 if row is None or not row[6] else checkpoint_plan(count, spot)[0]
                ctl(act, name, "set_ckpt", ck)
            self.last_gpu[name] = req

    def observe_hardware(self, o, rows):
        slow = set()
        for name, row in rows.items():
            if self.restarts.get(name, 0) and row[1] == "running" and row[7]:
                self.restarts[name] -= 1
        for e in o.get("ev", ()):
            name, ty = e.get("run"), e["type"]
            if name not in self.plans:
                continue
            if ty in ("failure", "preempt", "spike", "diverged", "slow_node"):
                self.restarts[name] = max(self.restarts.get(name, 0), 2 if ty == "failure" else 1)
                slow.add(name)
        for name, row in rows.items():
            st, batch = self.plans.get(name), self.batches.get(name)
            if not st or not batch or not row[7] or row[2] <= st["seen_d"] or name in slow:
                continue
            util = min(1., 2 * batch / row[7])
            waste = row[5] / util
            if .5005 < waste < .998:
                measured = batch * (2 * waste - 1) / (1 + st["seen_d"] / 50) ** .4
                if 191 <= measured <= 641:
                    self.market.batch_base = .25 * self.market.batch_base + .75 * clip(measured, 192., 640.)

    def restart_allocation(self, free, name, row, act, t):
        # A restarting job cannot consume training tokens for these hours.
        # Keep a small allocation for the restart and give its peers the rest.
        req = {}
        for m in free:
            if free[m] > 0:
                req[m] = min(16, free[m])
                free[m] -= req[m]
                break
        self.assign(act, name, row, req, sum(req.values()), t)
        self.last_split = None

    def account_training(self, rows):
        for name, row in rows.items():
            st = self.plans.get(name)
            if not st:
                continue
            delta = row[2] - st["seen_d"]
            if delta:
                st["seen_d"] = row[2]
                for j, share in enumerate(st["mix"]):
                    st["used"][j] = max(0., st["used"][j] + share * delta)
                    st["contamination"] += share * delta * self.sci.c[j]

    def rebalance_data(self, rows, act):
        for name, row in rows.items():
            st = self.plans.get(name)
            if not st or row[1] != "running" or not .04 < row[2] / st["target"] < .85:
                continue
            fractions = self.sci.mix(st["target"], st["used"])
            if sum(abs(a - b) for a, b in zip(fractions, st["mix"])) > .095:
                st["mix"] = fractions
                ctl(act, name, "set_mix", {k: f for k, f in zip(DOMAINS, fractions) if f})

    def step(self, o):
        if o["bk"]:
            return {}
        t = o["t"]
        act = {}
        rows = {row[0]: row for row in o["runs"]}
        self.observe_hardware(o, rows)
        self.account_training(rows)
        self.market.observe(o)
        self.feedback(o, act, rows)
        self.research(o, act)
        market = self.market
        science = self.sci
        if "wk" in o or t % 24 == 0 or any(e["type"] == "tech" for e in o.get("ev", ())):
            self.data(o, act)
        if t == 0:
            act["run"] = science.experiments()
        elif not self.estimated and len(science.measure) == len(science.probes):
            if self.domain_phase == -1:
                science.fit()
                if self.end < 700:
                    self.estimated = True
                else:
                    self.domain_phase = 0
                    act["run"] = science.domain_experiments(0)
            elif len(science.domain_losses) == 7 * (self.domain_phase + 1):
                self.domain_phase += 1
                if self.domain_phase == 3:
                    science.fit_domains()
                    self.estimated = True
                else:
                    act["run"] = science.domain_experiments(self.domain_phase)
        if self.estimated and self.active is None and self.index + 1 < len(self.deadlines) and t < self.end - 97:
            self.index += 1
            if self.parallel:
                name, self.parallel = self.parallel, None
                if not self.plans[name].get("done"):
                    self.active = name
                    st = self.plans[name]
                    st["last_t"] = t
                    st["last_d"] = rows[name][2] if name in rows else 0.
                    st["rate"] = .80
            elif self.waiting:
                self.active, self.waiting = self.waiting, None
                ctl(act, self.active, "resume")
                st = self.plans[self.active]
                st["start"] = st["last_t"] = t
            else:
                self.active = self.plan(self.index, t, o, act)
        st = self.plans.get(self.active)
        row = rows.get(self.active)
        if st and st["companion"] and not self.parallel:
            virtual_start = t + int(max(0, st["goal"] - t) * .45)
            self.parallel = self.plan(self.index + 1, virtual_start, o, act, ahead=True)
            ctl(act, self.parallel, "resume")
            self.last_split = None
        if st and row and row[1] not in ("done", "stopped"):
            self.move_target(o, act, st, row)
            if row[6] and row[2] > 0 and t == self.end - 100 and st["last_pub"] < t - 40:
                self.publish(o, act, self.active, row[2], row[6], True)
            elif row[6] and t % 84 == 0 and .06 < row[2] / st["target"] < .89:
                self.publish(o, act, self.active, row[2], row[6])
            if not self.waiting and not self.parallel and self.index + 1 < len(self.deadlines) and self.index >= 1:
                rate = expected_work(t, t + 1) * st["rate"]
                remaining = max(0., st["target"] - row[2]) * 300 * st["n"] / max(100., rate)
                if remaining < 550:
                    self.waiting = self.plan(self.index + 1, t + int(remaining), o, act, ahead=True)
        infer = .60 if "infer_opt_2" in self.tech else .80 if "infer_opt_1" in self.tech else 1.
        market_event = any(e["type"] in ("release", "audit_fail", "open_source") for e in o.get("ev", ()))
        if "wk" in o or market_event or t % 168 == 24:
            market.price(o, act, self.known_cont, infer)
        if "wk" in o:
            next_n = st["n"] if st else 11.
            if self.waiting:
                next_n = max(next_n, self.plans[self.waiting]["n"])
            if self.parallel:
                next_n = max(next_n, self.plans[self.parallel]["n"])
            market.buy(o, act, next_n)
        if "curriculum" in self.tech and t % 672 == 1:
            self.rebalance_data(rows, act)
        qtr = (t + 1) // 2190
        # Bridge a cash shortfall after establishing API sales. Small raises
        # cost less founder equity as recurring revenue grows.
        if (t > 650 and o["cash"] < 7 and qtr not in market.raised and
                (o["cash"] > 1 or market.peak_revenue > .005)):
            amount = max(50., min(205., 40 + market.peak_revenue * 1950))
            act["raise"] = [{"amount": amount}]
            market.raised.add(qtr)
        primary_on = st and (not row or row[1] != "review")
        side = rows.get(self.parallel)
        if side and t == self.end - 100 and side[6] and side[2] > 0 and side[1] not in ("done", "stopped"):
            self.publish(o, act, self.parallel, side[2], side[6], True)
        side_on = side and side[1] in ("running", "diverged")
        primary_down = bool(primary_on and self.restarts.get(self.active, 0))
        side_down = bool(side_on and self.restarts.get(self.parallel, 0))
        train = not self.estimated or (primary_on and not primary_down) or (side_on and not side_down)
        control = t % 84 == 0
        free = market.fleet(o, act, infer, train, control)
        if primary_down:
            self.restart_allocation(free, self.active, row, act, t)
            primary_on = False
        if side_down:
            self.restart_allocation(free, self.parallel, side, act, t)
            side_on = False
        if primary_on and side_on:
            change = self.last_split is None or set(free) != set(self.last_split) or any(
                abs(self.last_split.get(m, 0) - n) > max(8, n * .05) for m, n in free.items())
            if change or t % 12 == 0:
                d = row[2] if row else 0.
                remaining = max(0., st["target"] - d) * 300 * st["n"]
                pace = remaining * expected_work(t, t + 1) / max(100., expected_work(t, st["goal"]))
                req, count, extra, nc = market.split_workers(free, d, side[2], pace * 1.18)
                self.assign(act, self.active, row, req, count, t)
                self.assign(act, self.parallel, side, extra, nc, t)
                self.last_split = free
        elif primary_on:
            req, count, _ = market.workers(free, row[2] if row else 0.)
            self.assign(act, self.active, row, req, count, t)
        elif side_on:
            req, count, _ = market.workers(free, side[2])
            self.assign(act, self.parallel, side, req, count, t)
        return act


def make_bot(init):
    return Lab(init)


def main():
    first = sys.stdin.readline()
    if not first:
        return
    lab = make_bot(json.loads(first))
    print("{}", flush=True)
    for line in sys.stdin:
        msg = json.loads(line)
        if msg.get("type") == "end":
            print("{}", flush=True)
            break
        try:
            action = lab.step(msg)
            payload = json.dumps(action, allow_nan=False, separators=(",", ":")) if action else "{}"
        except (ArithmeticError, KeyError, IndexError, TypeError, ValueError):
            payload = "{}"
        sys.stdout.write(payload + "\n")
        sys.stdout.flush()


if __name__ == "__main__":
    main()
