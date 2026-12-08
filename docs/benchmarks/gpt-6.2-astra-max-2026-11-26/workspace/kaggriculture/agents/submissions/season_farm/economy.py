"""Forecast demand and the cash value of adding one more plot."""
from collections import Counter
from math import log1p, sqrt


CROPS = ('WHEAT', 'CARROT', 'TOMATO', 'STRAWBERRY', 'MELON')
ANIMALS = ('GOOSE', 'COW', 'SHEEP')
COST = dict(zip(CROPS + ANIMALS, (10, 20, 50, 100, 80, 300, 400, 500)))
YIELD = dict(zip(ANIMALS, ('EGG', 'MILK', 'WOOL')))
ITEMS = CROPS + tuple(YIELD.values()) + ('FERTILIZER',)
FIRST = dict(zip(CROPS + ANIMALS, (2, 2, 8, 10, 10, 4, 8, 6)))
INTERVAL = dict(zip(ANIMALS, (1, 2, 3)))
SHOPS = {
    'BAKERY': ('EGG', 'WHEAT'), 'PIZZA_SHOP': ('MILK', 'TOMATO', 'WHEAT'),
    'BRUNCH_SPOT': ('EGG', 'WHEAT', 'STRAWBERRY'), 'YARN_STORE': ('WOOL', 'WOOL'),
    'ICE_CREAM_SHOP': ('STRAWBERRY', 'MILK', 'WHEAT'), 'PET_CAFE': ('CARROT', 'CARROT'),
    'SMOOTHIE_SHOP': ('STRAWBERRY', 'MILK'), 'FARMERS_MARKET': ('WHEAT', 'CARROT', 'TOMATO', 'STRAWBERRY')
}
SHOP_MEAN = Counter(p for shop in SHOPS.values() for p in shop)


def price(item, surplus):
    x = abs(surplus)
    below = surplus < 0
    if item == 'WHEAT':
        p = 25 + sqrt(x) if below else 25 - (5 / log1p(400)) * log1p(x)
    elif item == 'STRAWBERRY':
        p = 120 + 8.4 * sqrt(x) if below else 120 - 1.92 * x
    elif item == 'MELON':
        p = 250 + 50 / log1p(300) * log1p(x) if below else 250 - 0.01 * x * x
    elif item == 'MILK':
        p = 160 + 96 / sqrt(122) * sqrt(x) if below else 160 - (256 / 122) * x
    elif item == 'WOOL':
        p = 200 + 40 / log1p(105) * log1p(x) if below else 200 - (640 / 11025) * x * x
    elif item == 'FERTILIZER':
        p = 100 - 0.2 * surplus
    else:
        base, thresh, amp = {'TOMATO': (60, 200, 24), 'CARROT': (35, 450, 35),
                             'EGG': (50, 332, 20)}[item]
        u = x / thresh
        if below:
            p = base + amp * (u + 8 * max(u - 1, 0) ** 2)
        elif item == 'EGG':
            p = 50 - 10 / log1p(332) * log1p(x)
        else:
            p = base - (36 if item == 'TOMATO' else 24.5) * sqrt(u)
    return max(1, p)


FLOOR_STOCK = {'WHEAT': 1e8, 'CARROT': 870, 'TOMATO': 544, 'STRAWBERRY': 62,
               'MELON': 158, 'EGG': 1e8, 'MILK': 76, 'WOOL': 59, 'FERTILIZER': 497}


# Sample the published price curves once. Fractional inventory in the projection
# is rounded to the nearest quoted unit.
_QUOTE_MIN = -2300
_QUOTE_MAX = 1450
_QUOTE = {p: [price(p,i) for i in range(_QUOTE_MIN,_QUOTE_MAX+1)] for p in ITEMS}

# New fields have little resale value. A profitable first harvest can still
# pay for more acreage and breeding stock long before the farm fills up.
EARLY = 1.7
RETIRE = .3
HIRE_SCALE = 2.0
WINTER = .55
DEMAND_SHARE = .35
# Field time, the initial livestock harvest and fungible feed have different
# values when both farms are actively supplying the town.
VALUE_SCALE = dict(zip(CROPS+ANIMALS,(.83,.92,.86,.92,1.27,1.72,1.4,1.43)))


def crop_age(kind, fertilize):
    if kind == 'WHEAT':
        return 3 if fertilize else 4
    return {'CARROT': 2 if fertilize else 3, 'MELON': 10, 'TOMATO': 11, 'STRAWBERRY': 16}[kind]


def fertilization(obs):
    p = obs['market']['prices']
    # Fertilizer on root crops buys at most two extra units. On fruit it can double several picks.
    return {'WHEAT': 1.85 * p['WHEAT'] > p['FERTILIZER'] + 3,
            'CARROT': 1.1 * p['CARROT'] > p['FERTILIZER'] + 3,
            'TOMATO': p['TOMATO'] * 2.1 > p['FERTILIZER'] + 2,
            'STRAWBERRY': p['STRAWBERRY'] * 1.5 > p['FERTILIZER'] + 2,
            'MELON': False}


class Forecast:
    def __init__(self, obs, fertilizer, backlog, rival_growth):
        self.day = day = obs['day']
        self.n = n = 30 - day
        self.fertilizer = fertilizer
        self.liquidity = max(0.,1 - (day/13)**2) * min(1., 2800/max(900,obs['farms'][obs['player']]['money']))
        self.surplus = {p: obs['market']['inventory'][p] - 10000 for p in ITEMS}
        self.ours = {p: [0.] * n for p in ITEMS}
        self.theirs = {p: [0.] * n for p in ITEMS}
        self.animals = 0
        self.plots = 0
        self.demand = {p: [] for p in ITEMS}
        shops = obs['town']['unlocked_shops']
        known = Counter(p for name in shops for p in SHOPS[name])
        for i in range(n):
            future_stores = max(0, min(8, (day + i) // 3) - len(shops))
            for p in ITEMS:
                demand = (1 + 6 * (known[p] + future_stores * SHOP_MEAN[p] / 8)) if p != 'FERTILIZER' else 0
                self.demand[p].append(demand)
        for side in range(2):
            ours = side == obs['player']
            output = self.ours if ours else self.theirs
            for row in obs['farms'][side]['tiles']:
                for t in row:
                    if not isinstance(t, dict):
                        continue
                    kind = t.get('animal') or t.get('crop')
                    if not kind:
                        continue
                    if ours:
                        self.animals += int(kind in ANIMALS)
                        self.plots += 1
                    planted = t.get('planted_day', t.get('placed_day'))
                    quality = 0.94 if ours else (0.90 if t.get('consecutive_unfed', 0) < 1 else 0.74)
                    self.add_existing(output, kind, planted, t, quality, ours)
                    if not ours and kind in ('WHEAT','CARROT'):
                        cycle = crop_age(kind, t.get('fertilized_until_day', -1) >= day-2)
                        delay = max(0, planted + cycle - day)
                        for i in range(delay+cycle,n,cycle):
                            output[kind][i] += (3.1 if kind == 'CARROT' else 4.1) * .68 ** ((i-delay)/cycle)
        for p in ITEMS:
            self.ours[p][0] += obs['private']['shed'].get(p, 0)
            held = backlog.get(p,0)
            if held:
                soon = min(5, n)
                for i in range(soon):
                    self.theirs[p][i] += 0.58 * held / soon
                self.theirs[p][-1] += 0.42 * held
        self.p = {}
        self.plans = {}
        for kind in CROPS + ANIMALS:
            self.plans[kind] = self.make_project(kind)
        opponent = obs['farms'][1-obs['player']]
        rivals = sum(1 for row in opponent['tiles'] for t in row if isinstance(t,dict) and (t.get('crop') or t.get('animal')))
        self.contested = day >= 2 and rivals >= 10
        self.discount = [1/(1+(.023 if day<9 else .010)*i) for i in range(n)]
        self.uncertainty = [1/(1+.018*i) for i in range(n)]
        self.cash_cache = {}
        self.base_margin = {}
        self.project_rival_growth(obs, rival_growth)
        for p in ITEMS:
            self.refresh(p)
        self.flow_by_item = {}
        self.quota = {}
        if self.contested:
            for p in ITEMS:
                self.base_margin[p] = self.expected_margin(p, ())
            for k in CROPS + ANIMALS:
                by_item = {}
                for i,p,qty in self.plans[k][0]:
                    if p not in by_item:
                        by_item[p] = [0.] * n
                    by_item[p][i] += qty
                self.flow_by_item[k] = by_item
        self.rush = {}
        for p in ITEMS:
            stock = self.surplus[p]
            imminent = 0.76 * self.theirs[p][0] + (0.23 * self.theirs[p][1] if n > 1 else 0)
            imminent += 0.25 * backlog.get(p,0) - 0.50 * self.demand[p][0]
            self.rush[p] = max(0, price(p,stock) - price(p,stock+max(0,imminent)))

    def expected_margin(self, item, added):
        # Integrate the joint sale ladder. The comparison includes changes to the
        # prices of all later sales by both farms, plus town consumption each day.
        stock = self.surplus[item]
        table = _QUOTE[item]
        own, rival, demand = self.ours[item], self.theirs[item], self.demand[item]
        floor = FLOOR_STOCK[item]
        margin = 0.
        for i in range(self.n):
            a = own[i] + (added[i] if added else 0.)
            b = rival[i]
            start = stock - .48*demand[i]
            finish = start+a+b
            mid = .5*(start+finish)
            scale = self.uncertainty[i]
            m = int(max(_QUOTE_MIN,min(_QUOTE_MAX,mid*scale if mid<0 else mid)))-_QUOTE_MIN
            mean_price = table[m]
            if abs(a+b)>6:
                l = int(max(_QUOTE_MIN,min(_QUOTE_MAX,start*scale if start<0 else start)))-_QUOTE_MIN
                h = int(max(_QUOTE_MIN,min(_QUOTE_MAX,finish*scale if finish<0 else finish)))-_QUOTE_MIN
                mean_price = (table[l]+4*mean_price+table[h])/6
            margin += self.discount[i] * (a-b) * mean_price
            stock = min(floor,finish) - .52*demand[i]
        return margin

    def project_rival_growth(self, obs, recent_growth):
        # Estimate the supply from expansion which has not yet appeared as mature
        # stock. A farm with little activity does not justify such a forecast.
        if self.day < 2 or self.day > 22:
            return
        other = obs['farms'][1-obs['player']]
        kinds = Counter(t.get('animal') or t.get('crop') for row in other['tiles'] for t in row if isinstance(t,dict))
        kinds.pop(None,None)
        occupied = sum(kinds.values())
        if occupied < 10:
            return
        activity = min(1., (occupied-8)/15)
        cash = other['money']
        accessible = 25*len(other['unlocked_quadrants'])
        potential = min(100, accessible + (35 if cash > 4000 or self.day >= 8 else 13))
        available = min(33, max(0.,potential - occupied + .42*(kinds['CARROT']+kinds['WHEAT'])))
        if available <= 1:
            return
        additions = {}
        for c in CROPS + ANIMALS:
            if self.day + 2 + FIRST[c] > 29:
                continue
            p = YIELD.get(c,c)
            rate = {'SHEEP':1.3, 'COW':1.45,'GOOSE':1.9,'STRAWBERRY':.44,
                    'TOMATO':.59,'WHEAT':1.10,'CARROT':1.12,'MELON':.57}[c]
            if c == 'MELON':
                unmet = 0.
            else:
                t = min(self.n-1, FIRST[c]+4)
                draw = self.demand[p][t] + max(0,-self.surplus[p]) / max(7,self.n)
                if c=='WHEAT':
                    draw += .65*sum(kinds[k] for k in ANIMALS)
                unmet = max(0., .48*draw/rate - kinds[c])
            growth = 3.3 * recent_growth.get(c,0.) + .34 * unmet
            additions[c] = min(16 if c in CROPS else 9, growth)
        scale = activity * min(1.,available/max(1.,sum(additions.values())))
        for c,count in additions.items():
            if count*scale < .18:
                continue
            for start,share in ((2,.45),(5,.55)):
                for i,p,q in self.plans[c][0]:
                    if start+i < self.n:
                        self.theirs[p][start+i] += q * count * scale * share

    def add_existing(self, output, kind, planted, tile, weight, ours):
        day = self.day
        age = day - planted
        if kind in ANIMALS:
            product = YIELD[kind]
            interval = INTERVAL[kind]
            output[product][0] += weight * tile['yield_units']
            for i in range(self.n):
                a = age + i
                if i:
                    output['FERTILIZER'][i] += weight * (0.91 if ours else 0.77)
                    if a >= FIRST[kind] and (a - FIRST[kind]) % interval == 0:
                        units = (4 if kind == 'GOOSE' else 6) if a == FIRST[kind] else 1 + interval
                        output[product][i] += weight * units
                if day + i < 29:
                    output['WHEAT'][i] -= weight * (0.96 if ours else 0.84)
            return
        fert = self.fertilizer[kind] if ours else tile.get('fertilized_until_day', -1) >= day - 3
        end = crop_age(kind, fert)
        if kind in ('TOMATO', 'STRAWBERRY'):
            interval = 1 if kind == 'TOMATO' else 2
            output[kind][0] += weight * tile['yield_units']
            covered = tile.get('fertilized_until_day',-1)
            for a in range(FIRST[kind], end + 1, interval):
                if age < a < age + self.n:
                    output[kind][a - age] += weight * (2 if fert else 1)
                    water_day = planted+a-1
                    if fert and water_day > covered:
                        output['FERTILIZER'][water_day-day] -= weight
                        covered = water_day+2
        else:
            i = min(self.n - 1, max(0, end - age))
            if age + i >= FIRST[kind]:
                maximum = 6 if kind in ('WHEAT', 'MELON') else 4
                growth_start = {'WHEAT': 2, 'CARROT': 2, 'MELON': 6}[kind]
                waterings = max(0, age + i - max(age, growth_start) + 1)
                units = min(maximum, tile['yield_units'] + waterings * (2 if fert else 1))
                output[kind][i] += units * weight
                if fert and tile['yield_units'] < maximum:
                    start = max(day,planted+growth_start)
                    if start <= day+i and start > tile.get('fertilized_until_day',-1):
                        output['FERTILIZER'][start-day] -= weight

    def make_project(self, kind):
        """Expected flow (days from now, item, units), and occupancy until the next planting."""
        n = self.n
        flows = []
        if kind in ANIMALS:
            interval = INTERVAL[kind]
            for i in range(n):
                if i:
                    flows.append((i, 'FERTILIZER', 0.97))
                if i < n-1:
                    flows.append((i, 'WHEAT', -1))
                if i >= FIRST[kind] and (i - FIRST[kind]) % interval == 0:
                    units = (4 if kind == 'GOOSE' else 6) if i == FIRST[kind] else (1 + interval)
                    flows.append((i, YIELD[kind], units))
            return flows, n - 0.5
        fert = self.fertilizer[kind]
        end = min(crop_age(kind, fert), n - 1)
        if end < FIRST[kind]:
            return [], n
        if kind in ('TOMATO', 'STRAWBERRY'):
            interval = 1 if kind == 'TOMATO' else 2
            last_application = -10
            for i in range(FIRST[kind], end + 1, interval):
                if fert and i - 1 > last_application + 2:
                    last_application = i - 1
                    flows.append((last_application, 'FERTILIZER', -1))
                flows.append((i, kind, 2 if fert else 1))
        elif kind == 'MELON':
            flows.append((end, kind, 6))
        else:
            if fert:
                flows.append((2, 'FERTILIZER', -1))
            flows.append((end, kind, min(6 if kind == 'WHEAT' else 4, 1 + (end - 1) * (2 if fert else 1))))
        return flows, max(1, end)

    def refresh(self, item):
        stock = self.surplus[item]
        prices = []
        impact = []
        persist = []
        our = self.ours[item]
        opp = self.theirs[item]
        for i in range(self.n):
            demand = self.demand[item][i]
            incoming = our[i] + opp[i]
            # Future capacity will cover part of a deep shortage before this plot matures.
            mid = stock + 0.52 * incoming - 0.65 * demand
            if mid < 0:
                mid *= 1 / (1 + 0.029 * i)
            prices.append(price(item, mid))
            base = stock - 0.55 * demand
            if incoming and abs(our[i] - opp[i]) > 0.01:
                gradient = (price(item, base + incoming) - price(item, base)) / incoming
                impact.append(gradient * (our[i] - opp[i]))
            else:
                impact.append(0)
            persist.append(stock + incoming - demand < FLOOR_STOCK[item])
            stock = min(FLOOR_STOCK[item], stock + incoming - demand)
        # A marginal sale changes the price received on all later sales until the
        # market reaches its floor. Count the cash effect on both farms.
        later = 0.
        for i in range(self.n-1, -1, -1):
            p = prices[i]
            if not persist[i]:
                later = 0.
            correction = 0.60 * (later + 0.5 * impact[i])
            prices[i] = max(1., p + max(-.85*p, min(.70*p, correction)))
            later = .89 * (impact[i] + later)
        self.p[item] = prices
        if hasattr(self,'quota'):
            self.quota.pop(item,None)

    def demand_share(self,kind):
        p=YIELD[kind]
        if p not in self.quota:
            start=FIRST[kind]
            own=self.ours[p]
            rival=self.theirs[p]
            need=self.demand[p]
            before=self.surplus[p]+sum(own[:start])+sum(rival[:start])-sum(need[:start])
            # The additional units which would still transact above a profitable
            # price include the current shortage and the future town purchases.
            capacity=(33 if kind=='SHEEP' else 39) - before + sum(need[start:])
            target=max(0.,.60*capacity,capacity-.87*sum(rival[start:]))
            shortfall=max(0.,target-sum(own[start:]))/max(15.,target)
            self.quota[p]=shortfall*(1+1/INTERVAL[kind])*sum(self.p[p][start:start+6])/max(1,len(self.p[p][start:start+6]))
        return self.quota[p]

    def add_project(self, kind):
        flows, _ = self.plans[kind]
        changed = set()
        for i, item, units in flows:
            self.ours[item][i] += units
            changed.add(item)
        for item in changed:
            self.refresh(item)
        if self.contested:
            self.cash_cache.clear()
            for item in changed:
                self.base_margin[item] = self.expected_margin(item, ())
        self.plots += 1
        if kind in ANIMALS:
            self.animals += 1

    def project_score(self, kind):
        flows, duration = self.plans[kind]
        if not flows or self.n <= FIRST[kind]:
            return -1e6
        revenue = -COST[kind]
        for i, item, units in flows:
            revenue += self.p[item][i] * units * (1 / (1 + (0.025 if self.day < 8 else 0.009) * i))
        wage = 2.4 + 0.08 * max(0, self.plots - 32) + .35 * max(0,self.animals-14)
        labor = wage * {'WHEAT': 2.75, 'CARROT': 3.0, 'TOMATO': 2.35, 'STRAWBERRY': 1.85,
                        'MELON': 1.9, 'GOOSE': 4.9, 'SHEEP': 4.45, 'COW': 4.55}[kind]
        if self.contested:
            if kind not in self.cash_cache:
                improvement = -COST[kind]
                for item, added in self.flow_by_item[kind].items():
                    improvement += self.expected_margin(item,added) - self.base_margin[item]
                self.cash_cache[kind] = improvement
            revenue = .30*revenue + .70*self.cash_cache[kind]
        normal = revenue / duration
        if self.liquidity or (RETIRE and kind in ANIMALS):
            earned = -COST[kind]
            finance = 0.
            best = -1e6
            for i,item,qty in flows:
                amount = self.p[item][i] * qty
                if self.liquidity and i < 9:
                    finance += (1-i/9) * amount
                earned += amount / (1 + .018*i)
                if kind in ANIMALS and item == YIELD[kind]:
                    best = max(best,earned/(i+2.0))
            if kind in ANIMALS:
                normal += RETIRE*max(0.,best-normal)
            normal += EARLY*self.liquidity*(finance-.70*COST[kind])/6
        rate = HIRE_SCALE
        if kind in ('WHEAT','CARROT'):
            rate *= 1-WINTER*max(0,min(1,(self.day-13)/8))
        bonus = DEMAND_SHARE*self.demand_share(kind) if self.contested and kind in ('SHEEP','COW') else 0.
        return normal * VALUE_SCALE[kind] - rate*labor + bonus
