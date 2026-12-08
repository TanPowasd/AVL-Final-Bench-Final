"""Kaggriculture competition entry."""
from collections import Counter

from economy import ANIMALS, COST, CROPS, ITEMS
from planner import make_day, start_shift
from routing import DIST, HOME, FIB, walk
from trading import holding_values, retain
from market_watch import MarketWatch


def deposit(shed, bag):
    room = max(0, 100 - sum(shed.values()))
    for p,n in bag.items():
        take = min(n,room)
        shed[p] += take
        room -= take


class Agent:
    def __init__(self):
        self.day = -1

    def start_day(self, obs):
        self.day = obs['day']
        self.routes, self.want_land, self.forecast, jobs = make_day(obs, self.watch.stock, self.watch.rival_growth)
        self.values = holding_values(self.forecast)
        self.initial_quads = len(obs['farms'][obs['player']]['unlocked_quadrants'])
        self.seeds_needed = Counter(op[1] for r in self.routes for _, op in r.ops if op[0] == 'PLANT')
        assigned = {j.cell for r in self.routes for j in r.jobs}
        self.leftover = [job for p,job in jobs.items() if p not in assigned]
        self.water_claims = {p for p,j in jobs.items() if ['WATER'] in j.ops}
        self.worker_count = 0
        self.hire_until = 8

    def bind_routes(self, positions):
        # Hires created across order slots need not appear at the nominal spawn.
        # Commit each route when its worker actually arrives at the barn.
        for i in range(self.worker_count, min(len(positions),len(self.routes))):
            x, y = positions[i]
            p = 10*y+x
            def priority(j):
                r = self.routes[j]
                dest = r.ops[0][0] if r.ops else p
                return (r.length * .25 - DIST[p][dest] + 3*any(k.early >= 7 for k in r.jobs)
                        + min(r.value, 1800)*0.0005)
            j = max(range(i,len(self.routes)), key=priority)
            self.routes[i], self.routes[j] = self.routes[j], self.routes[i]
        self.worker_count = len(positions)

    def spare_job(self, r, pos, inv, shed, seeds, tiles, hour):
        last = self.day == 29
        limit = 22 if last else 23
        best_score = 0
        chosen = None
        for j in self.leftover:
            cell = j.cell
            if tiles[cell//10][cell%10] == 'LOCKED':
                continue
            duration = DIST[pos][cell] + len(j.ops)
            if last:
                duration += 1 + DIST[cell][HOME[cell]]
            needs = {p:q-inv.get(p,0) for p,q in j.load.items() if q > inv.get(p,0)}
            if needs:
                if not all(shed.get(p,0) >= q for p,q in needs.items()):
                    continue
                via = HOME[pos]
                duration += DIST[pos][via] + DIST[via][cell] - DIST[pos][cell] + len(needs)
            if hour + duration > limit:
                continue
            if any(op[0] == 'PLANT' and not seeds[op[1]] and self.cash < 100 + COST[op[1]] for op in j.ops):
                continue
            score = j.value / max(1, duration)
            if score > best_score:
                best_score, chosen = score, (j,needs)
        if chosen:
            j, needs = chosen
            self.leftover.remove(j)
            r.ops.extend((j.cell,op) for op in j.ops)
            r.need.update(needs)
            for op in j.ops:
                if op[0] == 'PLANT':
                    self.seeds_needed[op[1]] += 1
            return True
        return False

    def worker(self, idx, pos, inv, shed, seeds, tiles, hour):
        home = HOME[pos]
        distance = DIST[pos][home]
        last = self.day == 29
        if last and hour + distance >= 22:
            if distance:
                return walk(pos, home)
            if inv:
                deposit(shed,inv)
                return ['DROP']
            return ['PASS']
        if idx >= len(self.routes):
            if inv and not distance:
                deposit(shed,inv)
                return ['DROP']
            return walk(pos,home) if inv else ['PASS']
        r = self.routes[idx]
        if r.need:
            if distance:
                return walk(pos, home)
            for item in tuple(r.need):
                n = min(r.need[item], shed[item])
                if n > 0:
                    shed[item] -= n
                    r.need[item] -= n
                    if not r.need[item]:
                        del r.need[item]
                    return ['PICKUP', item, n]
            if hour < r.pickup_deadline:
                return ['PASS']
            r.need.clear()
        cargo = sum(n for p, n in inv.items() if p in ITEMS and p not in ('WHEAT', 'FERTILIZER'))
        # Goods on a passing worker can be entered in a sell order this same hour.
        if not distance and inv and r.index < len(r.ops) and hour > 2:
            cell, next_op = r.ops[r.index]
            if cargo >= 4 and cell != pos and hour + r.length - r.index < 26:
                item = max((p for p in inv if p not in ('WHEAT', 'FERTILIZER') and p in ITEMS),
                           key=lambda p: inv[p] * self.prices.get(p, 0))
                shed[item] += min(inv[item],max(0,100-sum(shed.values())))
                return ['PLACE', item, inv[item]]
        while r.index < len(r.ops):
            cell, op = r.ops[r.index]
            if pos != cell:
                if last and hour + DIST[pos][cell] + DIST[cell][HOME[cell]] + 2 > 23:
                    r.index = len(r.ops)
                    break
                return walk(pos, cell)
            name = op[0]
            if name == 'UNLOAD':
                required = Counter()
                for _, future in r.ops[r.index+1:]:
                    if future[0] == 'FEED':
                        required['WHEAT'] += 1
                    elif future[0] == 'FERTILIZE':
                        required['FERTILIZER'] += 1
                goods = [p for p in inv if p in ITEMS and inv[p] > required[p]]
                if goods:
                    item = max(goods, key=lambda p: self.prices[p]*(inv[p]-required[p]))
                    qty = inv[item] - required[item]
                    shed[item] += min(qty,max(0,100-sum(shed.values())))
                    if len(goods) == 1:
                        r.index += 1
                    return ['PLACE',item,qty]
                r.index += 1
                continue
            if tiles[pos // 10][pos % 10] == 'LOCKED' and self.want_land and hour < 5:
                return ['PASS']
            if name == 'PLANT':
                crop = op[1]
                if seeds[crop] <= 0 and (hour < 5 or self.cash >= COST[crop] and hour < 22):
                    return ['PASS']
                self.seeds_needed[crop] -= 1
                if seeds[crop] <= 0:
                    r.index += 1
                    continue
                seeds[crop] -= 1
            if name == 'PLACE' and not inv.get(op[1], 0):
                r.index += 1
                continue
            if name in ('FEED', 'FERTILIZE') and not inv.get('WHEAT' if name == 'FEED' else 'FERTILIZER'):
                r.index += 1
                continue
            r.index += 1
            return op
        if inv:
            if not distance:
                deposit(shed,inv)
                return ['DROP']
            if last or hour + distance <= 20 and (cargo > 2 or self.cash < 2000):
                return walk(pos, home)
        if hour <= 21 and self.spare_job(r,pos,inv,shed,seeds,tiles,hour):
            # The finite list loses one element on every assignment.
            return self.worker(idx,pos,inv,shed,seeds,tiles,hour)
        if not last and hour >= 5:
            # Use the return trip to water a nearby plot one day early.
            for cell in (pos, pos-1 if pos % 10 else pos, pos+1 if pos % 10 < 9 else pos,
                         pos-10 if pos >= 10 else pos, pos+10 if pos < 90 else pos):
                if cell in self.water_claims or (cell != pos and hour >= 23):
                    continue
                t = tiles[cell//10][cell%10]
                if isinstance(t,dict) and t.get('crop') and not t['watered_today'] and t['max_lifespan_step'] != self.day*24:
                    self.water_claims.add(cell)
                    if cell == pos:
                        return ['WATER']
                    r.ops.append((cell,['WATER']))
                    return walk(pos,cell)
        if inv and distance:
            return walk(pos,home)
        return ['PASS']

    def act(self, observation):
        obs = observation
        farm = obs['farms'][obs['player']]
        hour = obs['hour']
        if self.day < 0 or obs['step'] == 0:
            self.watch = MarketWatch()
        self.watch.observe(obs)
        if self.day != obs['day'] or obs['step'] == 0:
            self.start_day(obs)
        self.prices = obs['market']['prices']
        self.cash = farm['money']
        start_shift(self, obs)
        priv = obs['private']
        shed = Counter(priv['shed'])
        seeds = Counter(priv['seeds'])
        actions = []
        positions = [farm['farmer']] + farm['hands']
        self.bind_routes(positions)
        for i, ((x, y), inv) in enumerate(zip(positions, priv['inventories'])):
            actions.append(self.worker(i, x + 10 * y, inv, shed, seeds, farm['tiles'], hour))
        need = Counter()
        for r in self.routes:
            need.update(r.need)
        hires = max(0, len(self.routes) - 1 - len(farm['hands'])) if hour <= self.hire_until else 0
        funds = sum(max(0, n-shed[p]) * (COST.get(p, 0) if p in ANIMALS else self.prices[p])
                    for p,n in need.items())
        funds += sum(max(0,self.seeds_needed[c] - seeds[c]) * COST[c] for c in CROPS)
        funds += sum(FIB[len(farm['hands']):len(farm['hands'])+hires])
        if self.want_land and len(farm['unlocked_quadrants']) == self.initial_quads:
            funds += (1000,2000,4000)[self.initial_quads-1]
        carrying = sum(sum(bag.values()) for bag in priv['inventories'])
        kept = retain(obs, shed, need, carrying, funds, self.values)
        orders = []
        sales = sorted(((p, shed[p] - need[p] - kept.get(p,0)) for p in ITEMS
                        if shed[p] > need[p] + kept.get(p,0)), key=lambda z: -z[1] * (self.prices[z[0]] + 2*self.forecast.rush[z[0]]))
        if hour < 3 and hires and self.cash >= 600:
            first_sales, later_sales = sales[:3], sales[3:]
        else:
            first_sales, later_sales = sales, []
        for p, n in first_sales:
            orders.append(['SELL', p, n])
        if self.want_land and len(farm['unlocked_quadrants']) == self.initial_quads:
            orders.append(['BUY_LAND'])
        first = min(hires, max(0, 7 - len(farm['hands'])))
        orders.extend([['HIRE'] for _ in range(first)])
        for item in ('WHEAT', 'FERTILIZER') + ANIMALS:
            qty = need[item] - shed[item]
            if qty > 0:
                orders.append(['BUY_ANIMAL' if item in ANIMALS else 'BUY_PRODUCT', item, qty])
        orders.extend([['HIRE'] for _ in range(hires - first)])
        orders.extend(['SELL',p,n] for p,n in later_sales)
        for c in CROPS:
            qty = self.seeds_needed[c] - seeds[c]
            if qty > 0:
                orders.append(['BUY_SEED', c, qty])
        orders = orders[:10]
        self.watch.orders(obs,orders)
        return {'farmer': actions[0], 'hands': actions[1:], 'market': orders}
