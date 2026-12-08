"""Estimate unsold competing harvests from public tile and market changes."""
from collections import Counter
from economy import CROPS, FIRST, ITEMS, SHOPS, YIELD
from reserve import Reserves


class MarketWatch:
    def __init__(self):
        self.stock = Counter()
        self.reserves = Reserves()
        self.market = None
        self.history = []
        self.rival_growth = {}
        self.plots = []
        self.hungry = []
        self.own_net = Counter()
        self.town = Counter()

    def observe(self, obs):
        market = obs['market']['inventory']
        other = obs['farms'][1-obs['player']]
        tiles = other['tiles']
        if obs['hour'] == 0:
            counts = Counter(t.get('animal') or t.get('crop') for row in tiles for t in row if isinstance(t,dict))
            counts.pop(None,None)
            self.history.append(counts)
            older = self.history[max(0,len(self.history)-4)]
            span = max(1,min(3,len(self.history)-1))
            self.rival_growth = {k:max(0.,(v-older[k])/span) for k,v in counts.items()}
        if self.market is not None:
            for x, y, kind, amount, lifespan in self.plots:
                now = tiles[y][x]
                same = isinstance(now,dict) and (now.get('animal') or now.get('crop')) == kind
                after = now.get('yield_units', 0) if same else 0
                ordinary_decay = int(lifespan >= 0 and self.last_step >= lifespan and (self.last_step-lifespan) % 2 == 0)
                if amount > after + ordinary_decay:
                    product = YIELD.get(kind, kind)
                    self.stock[product] += amount - after - ordinary_decay
            for p in ITEMS:
                traded = market[p] - self.market[p] + self.town[p] - self.own_net[p]
                if p in ('WHEAT','FERTILIZER'):
                    self.reserves.record(p,traded-self.town[p])
                if p == 'WHEAT':
                    fed = 0
                    for x,y in self.hungry:
                        t = tiles[y][x]
                        if isinstance(t,dict) and t.get('animal'):
                            fed += int(t['fed_today'] or (obs['hour'] == 0 and t['consecutive_unfed'] == 0))
                    self.stock[p] = min(100,max(0,self.stock[p] - traded - fed))
                elif p != 'FERTILIZER':
                    self.stock[p] = min(140, max(0, self.stock[p] - max(0,traded)))
                    if obs['market']['prices'][p] <= 2:
                        self.stock[p] *= 0.95
            if obs['hour'] == 0:
                total = sum(self.stock.values())
                factor = min(.99, 100 / max(1,total))
                for p in self.stock:
                    self.stock[p] *= factor
        self.market = dict(market)
        self.last_step = obs['step']
        self.town.clear()
        if self.last_step % 24 == 0:
            self.town.update(p for p in ITEMS if p != 'FERTILIZER')
        if self.last_step % 4 == 0:
            for shop in obs['town']['unlocked_shops']:
                self.town.update(SHOPS[shop])
        self.plots.clear()
        self.hungry.clear()
        for x, y in {tuple(q) for q in [other['farmer']] + other['hands']}:
            t = tiles[y][x]
            if isinstance(t,dict) and t.get('animal') and not t['fed_today']:
                self.hungry.append((x,y))
            if not isinstance(t,dict) or not t.get('yield_units'):
                continue
            kind = t.get('animal') or t.get('crop')
            if kind in CROPS and obs['day'] - t['planted_day'] < FIRST[kind]:
                continue
            self.plots.append((x, y, kind, t['yield_units'], t.get('max_lifespan_step',-1)))

    def orders(self, obs, orders):
        self.own_net.clear()
        for order in orders:
            if order[0] == 'SELL':
                p, n = order[1:]
                if obs['market']['prices'][p] > 1:
                    self.own_net[p] += n
            elif order[0] == 'BUY_PRODUCT':
                self.own_net[order[1]] -= order[2]
