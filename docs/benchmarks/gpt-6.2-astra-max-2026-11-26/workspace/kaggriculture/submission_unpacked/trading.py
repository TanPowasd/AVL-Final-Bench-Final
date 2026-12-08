"""Value warehouse space using town consumption and visible competing production."""
from collections import Counter
from functools import lru_cache
from economy import ITEMS, price, FLOOR_STOCK


@lru_cache(maxsize=32768)
def quote(item, stock):
    return price(item, stock)


def holding_values(forecast):
    day = forecast.day
    values = {}
    for item in ITEMS:
        drift = 0
        sales = 0
        path = []
        # A sale before competing shipments pays more and also cuts their proceeds.
        for i in range(min(9, 30-day)):
            portion = 0.55 if i == 0 else 1.0
            opp = forecast.theirs[item][i]
            demand = forecast.demand[item][i]
            drift += portion * (demand - 1.7 * opp)
            sales += portion * forecast.ours[item][i]
            path.append((drift, sales, i + .65))
        values[item] = path
    return values


def retain(obs, shed, need, carrying, remaining_buys, values):
    day, hour = obs['day'], obs['hour']
    if day < 5 or day == 29:
        return {}
    farm = obs['farms'][obs['player']]
    prices = obs['market']['prices']
    cash = farm['money']
    credit = cash + sum(max(0, shed[p] - need[p]) * prices[p] for p in ITEMS)
    floor_cash = (4500 if len(farm['unlocked_quadrants']) < 4 else 1800) + remaining_buys
    if credit <= floor_cash:
        return {}
    value_budget = credit - floor_cash
    cap = 96 - sum(min(shed[p], need[p]) for p in shed) - sum(shed[a] for a in ('COW','SHEEP','GOOSE'))
    # Reserve room for the automatic overnight transfer, including the last few field actions.
    if hour >= 15:
        cap -= carrying + (min(16, (23-hour) * 2))
    else:
        cap -= 9
    if cap <= 0:
        return {}
    chunks = []
    inv = obs['market']['inventory']
    for p in ITEMS:
        available = shed[p] - need[p]
        if available <= 0:
            continue
        # The first retained unit is the last unit of a hypothetical immediate liquidation.
        for offset in range(0, available, 5):
            count = min(5, available - offset)
            stock = inv[p] - 10000 + available - offset - count * .5
            merit = 0
            for drift, own_sales, days in values[p]:
                s = min(FLOOR_STOCK[p], stock + 0.50 * max(0, own_sales - shed[p]))
                gain = quote(p, round(s - drift)) - quote(p, round(s))
                merit = max(merit, gain / (days + 0.6) ** 0.76)
            if merit > (2.4 if day < 12 else 0.65):
                chunks.append((merit, p, count))
    chunks.sort(reverse=True)
    result = Counter()
    for merit, p, count in chunks:
        count = min(count, cap, int(value_budget // max(1, prices[p])))
        if count > 0:
            result[p] += count
            cap -= count
            value_budget -= count * prices[p]
        if cap == 0:
            break
    return result
