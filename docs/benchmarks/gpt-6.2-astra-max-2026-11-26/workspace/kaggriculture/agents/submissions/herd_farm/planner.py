from collections import Counter
from economy import ANIMALS, COST, CROPS, FIRST, Forecast, INTERVAL, YIELD, crop_age, fertilization
from routing import BARN, DIST, FIB, HOME, Job, Route, distribute
from service import animal_service,reclaim


OPENING = ('GOOSE',) * 8 + ('MELON',) * 4 + ('WHEAT',) * 13
OPEN_LAND = False
EXPANSION = 1.


def crop_work(t, day, fert, cash, cell, forecast):
    c = t['crop']
    age = day - t['planted_day']
    ongoing = c in ('TOMATO', 'STRAWBERRY')
    goal_age = crop_age(c, fert[c])
    ripe = age >= FIRST[c]
    end = age >= goal_age or (day == 29 and ripe)
    if c == 'MELON' and t['yield_units'] < 4 and day < 29 and age < 12:
        end = False
    if c == 'CARROT' and ripe and day <= 3 and cash < 1150 and DIST[cell][HOME[cell]] <= 4:
        end = True
    if c == 'WHEAT' and ripe and day <= 4 and cash < 1250 and DIST[cell][HOME[cell]] <= 4:
        end = True
    if not ripe and day == 29:
        return [], False
    ops = []
    if ongoing:
        next_fruit = FIRST[c] <= age + 1 <= goal_age and (age + 1 - FIRST[c]) % (1 if c == 'TOMATO' else 2) == 0
        exposed = t['yield_units'] * forecast.rush[c] > 18 or (forecast.contested and age == FIRST[c])
        if t['yield_units'] and (end or exposed or (next_fruit and t['yield_units'] >= 3) or t['yield_units'] == 4):
            ops.append(['HARVEST'])
        if end:
            return ops, True
        if next_fruit and fert[c] and t['fertilized_until_day'] < day:
            ops.append(['FERTILIZE'])
        if (next_fruit and fert[c]) or t['consecutive_unwatered'] or age == 0:
            ops.append(['WATER'])
    else:
        window = 6 if c == 'MELON' else 2
        grow = window <= age <= {'WHEAT': 4, 'CARROT': 3, 'MELON': 12}[c]
        max_units = 4 if c == 'CARROT' else 6
        catch_up = c == 'MELON' and 8 <= age <= 10 and t['yield_units'] + 11 - age < 6
        if grow and (fert[c] or catch_up) and t['fertilized_until_day'] < day and t['yield_units'] < max_units:
            ops.append(['FERTILIZE'])
        if (grow and t['yield_units'] < max_units) or (not end and t['consecutive_unwatered']):
            ops.append(['WATER'])
        if ripe and end:
            ops.append(['HARVEST'])
            return ops, True
    return ops, False


def livestock_work(t, day, forecast, prices, cash, service, cost_per_hour):
    kind = t['animal']
    p = YIELD[kind]
    age = day - t['placed_day']
    first = FIRST[kind]
    interval = INTERVAL[kind]
    cap = 4 if kind == 'GOOSE' else 6
    productive_today = age + 1 >= first and (age + 1 - first) % interval == 0
    next_bonus = next((a-age for a in range(first, 34, interval) if a > age + 1), 35)
    next_yield = min(29-day, next_bonus)
    care_worth = max(forecast.p[p][next_yield], 0.66 * prices[p])
    full = t['yield_units'] >= cap
    tomorrow_amount = 1 + t.get('pending_care_bonus', 0) if productive_today else 0
    horizon = min(5, 29 - day)
    prospective = sum(forecast.p[p][:horizon+1])/(horizon+1)
    ops = []
    if service=='retire':
        if t['yield_units']:
            ops.append(['HARVEST'])
        if t['fertilizer_available'] and prices['FERTILIZER']>cost_per_hour:
            ops.append(['COLLECT_FERTILIZER'])
        return ops
    if t['yield_units'] and (day == 29 or day < 13 or cash < 3500 or full or forecast.rush[p] > 9
                             or t['yield_units'] + tomorrow_amount > cap
                             or prices[p] >= 1.13 * prospective):
        ops.append(['HARVEST'])
    if t['fertilizer_available'] and (prices['FERTILIZER'] >= (5 if day < 12 else 13)
                                      or day == 29 and prices['FERTILIZER'] >= 8):
        ops.append(['COLLECT_FERTILIZER'])
    if day < 29:
        care = next_bonus <= 29-day and (productive_today or t.get('pending_care_bonus', 0) < cap - 1)
        productive_feed = productive_today and t.get('pending_care_bonus', 0) > 0
        future_service = prices['FERTILIZER'] + prospective * (1 + 1 / interval)
        future_tick = next((a-age for a in range(first, 37, interval) if a>age), 35)
        has_yield_left = day + future_tick <= 29
        town_use = forecast.demand[p][min(2,29-day)]
        survival_value = max(future_service, prices['FERTILIZER'] + .62 * prices[p] * (1 + 1/interval))
        viable = (survival_value > 0.50 * prices['WHEAT'] + 5 and (has_yield_left or prices['FERTILIZER'] >= prices['WHEAT']*.52)
                  or has_yield_left and town_use >= 6 and prices[p] >= .25 * prices['WHEAT'])

        feed = ((t['consecutive_unfed'] > 0 and viable)
                or (productive_feed and max(.72 * prices[p],forecast.p[p][min(1,29-day)]) * t.get('pending_care_bonus',0) > prices['WHEAT'] * 0.55)
                or (care and care_worth > prices['WHEAT'] * 0.58 + 8))
        if service=='light':
            feed = t['consecutive_unfed']>0 or productive_feed and prospective*t.get('pending_care_bonus',0)>.57*prices['WHEAT']
            care = care and care_worth > cost_per_hour*1.3
        if feed:
            if t['consecutive_unfed'] and not (ops and ops[0] == ['HARVEST'] and forecast.rush[p] * t['yield_units'] > 100):
                ops.insert(0,['FEED'])
            else:
                ops.append(['FEED'])
        if feed and care and care_worth > 7:
            ops.append(['CARE'])
    return ops


def make_day(obs, backlog, rival_growth,last_crew):
    day = obs['day']
    farm = obs['farms'][obs['player']]
    shed = obs['private']['shed']
    seeds = obs['private']['seeds']
    prices = obs['market']['prices']
    fert = fertilization(obs)
    forecast = Forecast(obs, fert, backlog, rival_growth)
    modes,cost_per_hour = animal_service(obs,forecast,last_crew)
    assets = farm['money'] + sum(n * prices.get(p, 0) * 0.93 for p, n in shed.items())
    seed_stock = Counter(seeds)
    jobs = {}
    free = []
    for y, row in enumerate(farm['tiles']):
        for x, t in enumerate(row):
            cell = y * 10 + x
            if t == 'LOCKED':
                continue
            if not isinstance(t, dict) or ('crop' not in t and 'animal' not in t):
                free.append((cell, t))
            elif 'animal' in t:
                ops = livestock_work(t, day, forecast, prices, assets,modes.get(cell),cost_per_hour)
                product = YIELD[t['animal']]
                value = 70 + min(700, prices[product] * t['yield_units']) + prices['FERTILIZER']
                if t['consecutive_unfed'] and ['FEED'] in ops:
                    value += min(1100, max(0, 28 - day) * max(15, forecast.p[product][min(2,29-day)]))
                if ops:
                    fast = (['HARVEST'] in ops and day < 29 and
                            (t['yield_units'] * forecast.rush[product] >= 70 or
                             day <= 9 and t['yield_units'] >= 4 and assets < 3000))
                    jobs[cell] = Job(cell, ops, value, 7 if fast else 1 if t['yield_units'] else 0)
            else:
                ops, done = crop_work(t, day, fert, assets, cell, forecast)
                c = t['crop']
                if ops:
                    value = 55 + (prices[c] * (t['yield_units'] + 1) if ['HARVEST'] in ops else min(190, prices[c]))
                    if t['consecutive_unwatered'] and not done:
                        value += min(350, prices[c] * (2 if c in ('STRAWBERRY','MELON','TOMATO') else 1))
                    urgency = 2 if ['HARVEST'] in ops else 0
                    if urgency and day < 29 and (c == 'MELON' and day <= 15 and prices[c] > 70
                                                 or c not in ('WHEAT','CARROT') and t['yield_units']*forecast.rush[c] > 85):
                        urgency = 8
                    if urgency and day <= 5 and assets < 1300 and DIST[cell][HOME[cell]] <= 3:
                        urgency = 7
                    jobs[cell] = Job(cell, ops, value, urgency)
                if done:
                    free.append((cell, {'kind': 'SPENT'} if c in ('TOMATO', 'STRAWBERRY') else None))
    reclaim(obs,forecast,free,jobs,assets)
    # The project allocator adds back each replacement after selecting it.
    forecast.plots -= sum(isinstance(farm['tiles'][c//10][c%10],dict) and 'crop' in farm['tiles'][c//10][c%10] for c,_ in free)
    supplies = Counter()
    for j in jobs.values():
        supplies.update(j.load)
    nplots = sum(1 for row in farm['tiles'] for t in row if isinstance(t,dict) and (t.get('animal') or t.get('crop')))
    wages = 50 if day < 3 else 100 if nplots < 24 else 210 if nplots < 45 else 400 if nplots < 65 else 720
    available = assets - sum(q * (prices.get(p, 0) + 1) for p, q in supplies.items()) - wages
    want_land = False
    quads = len(farm['unlocked_quadrants'])
    if quads < 4 and (1 <= day <= 22 or day == 0 and OPEN_LAND):
        cost = (1000, 2000, 4000)[quads-1]
        threshold = (9 if quads == 3 else 13)
        reserve = (750,1550,3800)[quads-1]
        if forecast.contested and quads >= 2:
            threshold -= (4 if quads==3 else 2)*EXPANSION
            reserve += (3800 if quads==3 else 600)*EXPANSION
        if day == 0 or (len(free) < threshold and available > cost + reserve):
            want_land = True
            available -= cost
            for cell in range(100):
                x, y = cell % 10, cell // 10
                if (int(x >= 5) + 2 * int(y >= 5)) == quads:
                    free.append((cell, None))
    free.sort(key=lambda v: (DIST[v[0]][HOME[v[0]]], abs(v[0] % 10 - 4) + abs(v[0] // 10 - 4), v[0]))
    plants = []
    if day == 0:
        plants = list(OPENING[:len(free)])
    else:
        herd = sum(1 for row in farm['tiles'] for t in row if isinstance(t,dict) and t.get('animal'))
        cohorts = Counter()
        for row in farm['tiles']:
            for t in row:
                if isinstance(t,dict) and t.get('animal') in ANIMALS:
                    a=t['animal']
                    cohorts[a,t['placed_day']%INTERVAL[a]] += 1
        for k, _ in enumerate(free):
            viable = []
            for c in CROPS + ANIMALS:
                cost = 0 if seed_stock[c] > 0 else COST[c]
                if cost > available or day + FIRST[c] > 29:
                    continue
                score = forecast.project_score(c)
                if c in ANIMALS:
                    score -= max(0, herd - 19) * 1.7
                    if INTERVAL[c] > 1:
                        present = cohorts[c,day%INTERVAL[c]]
                        other = min(cohorts[c,j] for j in range(INTERVAL[c]) if j != day%INTERVAL[c])
                        score -= 3.2 * max(0, present-other-4)
                if day < 10:
                    per_plot = available / max(1, len(free)-k)
                    shadow = max(0, 1 - per_plot / 190)
                    score -= shadow * cost / (7 if c in ANIMALS else 9)
                if available < 1850 and day < 8:
                    score += (9 if c == 'CARROT' else 5 if c == 'WHEAT' else 0)
                    if c in ANIMALS:
                        score -= 6
                viable.append((score, c, cost))
            if not viable:
                break
            score, c, cost = max(viable)
            if score < 1:
                break
            plants.append(c)
            if c in ANIMALS:
                herd += 1
                cohorts[c,day%INTERVAL[c]] += 1
            forecast.add_project(c)
            available -= cost
            seed_stock[c] -= 1
    # Frequent animal visits and first-pick deliveries benefit most from the shortest walks.
    rank = {'COW': 0, 'SHEEP': 0, 'GOOSE': 0, 'WHEAT': 2, 'MELON': 1, 'CARROT': 3, 'TOMATO': 4, 'STRAWBERRY': 4}
    plants.sort(key=lambda c: rank[c])
    if day == 0 and OPEN_LAND:
        # Keep two small blocks of early cash crops within reach of the barn.
        # The inner corners remain available for selling the first melons.
        for idx in (3,4,9,10,15):
            if idx < len(plants) and 'CARROT' in plants[idx+1:]:
                k = plants.index('CARROT',idx+1)
                plants[idx], plants[k] = plants[k], plants[idx]
    for (cell, old), c in zip(free, plants):
        prev = jobs.get(cell)
        ops = list(prev.ops) if prev else []
        if c in ANIMALS:
            structure = 'COOP' if c == 'GOOSE' else 'PASTURE'
            if old and old.get('kind') != structure:
                ops.append(['DIG'])
            if not old or old.get('kind') != structure:
                ops.append(['BUILD_' + structure])
            ops.append(['PLACE', c, 1])
            if day == 0 or assets >= 1400:
                ops.extend((['FEED'],['CARE']))
        else:
            if old:
                ops.append(['DIG'])
            ops.extend((['PLANT', c], ['WATER']))
        plant_value = min(330, max(74, forecast.project_score(c) * 1.55 + 35))
        value = (prev.value if prev else 0) + (max(235,plant_value) if c in ANIMALS else plant_value)
        jobs[cell] = Job(cell, ops, value, prev.early if prev else 0)
    # When a day's harvest exceeds the barn, give the nearest loaded workers an
    # explicit delivery trip before the automatic evening transfer.
    loads = []
    total = 0
    urgent = 0
    for cell, j in jobs.items():
        t = farm['tiles'][cell//10][cell%10]
        if not isinstance(t,dict):
            continue
        if ['COLLECT_FERTILIZER'] in j.ops:
            total += 1
        if ['HARVEST'] not in j.ops:
            continue
        n = t['yield_units'] + int('crop' in t and t['crop'] not in ('TOMATO','STRAWBERRY') and ['WATER'] in j.ops)
        total += n
        if j.early >= 7:
            urgent += n
        elif t.get('crop') != 'WHEAT':
            loads.append((n/(2+DIST[cell][HOME[cell]]), n, j))
    if day < 29:
        for _, n, j in sorted(loads, key=lambda v:-v[0]):
            if total - urgent < 89:
                break
            j.early = 7
            urgent += n
    routes = distribute(list(jobs.values()), day, assets, forecast.contested)
    return routes, want_land, forecast, jobs


def start_shift(agent, obs):
    day, hour = obs['day'], obs['hour']
    if not 1 <= day <= 17 or hour not in (7, 12, 16):
        return
    f = obs['farms'][obs['player']]
    money = f['money']
    if money < (250 if day < 8 else 1000):
        return
    quads = len(f['unlocked_quadrants'])
    if agent.want_land and quads == agent.initial_quads:
        return
    busy = {c for r in agent.routes for c, op in r.ops[r.index:]}
    busy.update(j.cell for j in agent.leftover)
    cells = set()
    for y,row in enumerate(f['tiles']):
        for x,t in enumerate(row):
            p = 10*y+x
            if p not in busy and (t is None or isinstance(t,dict) and t.get('kind') == 'WEED'):
                cells.add(p)
    reserve = 90 if day < 7 else 480
    spend = money - reserve - sum(max(0,n-obs['private']['seeds'][p])*COST[p] for p,n in agent.seeds_needed.items())
    if len(cells) < 5 and quads < 4:
        cost = (1000,2000,4000)[quads-1]
        reserve = (450,850,1700)[quads-1]
        if agent.forecast.contested and quads >= 2:
            reserve += (5700 if quads==3 else 900)*EXPANSION
        if spend > cost + reserve:
            agent.want_land, agent.initial_quads = True, quads
            spend -= cost
            cells.update(p for p in range(100) if int(p%10 >= 5)+2*int(p//10>=5)==quads and p not in busy)
    if not cells or spend < 150:
        return
    positions = [10*y+x for x,y in [f['farmer']]+f['hands']]
    idle = [(r,positions[i]) for i,r in enumerate(agent.routes[:len(positions)])
            if r.index >= len(r.ops) and not r.need and not obs['private']['inventories'][i]]
    while cells and spend > 80:
        if idle:
            r, pos = idle.pop()
            new = False
        else:
            k = len(agent.routes)-1
            if k >= 13 or FIB[k] > min(spend*.12, (24-hour)*11):
                break
            pos = BARN[(k+1)%4]
            r = Route(pos,23-hour)
            new = True
        budget = 23-hour-int(new)
        added = False
        while cells and budget >= 2:
            feasible = [p for p in CROPS + ANIMALS if day+FIRST[p] <= 29 and COST[p]+(35 if p in ANIMALS else 0) <= spend]
            if not feasible:
                break
            def value(p):
                s = agent.forecast.project_score(p)
                if p in ANIMALS:
                    s -= max(0,agent.forecast.animals-23)*1.25 + max(0,hour-13)*2.3
                return s - max(0,125-spend/max(1,len(cells)))*COST[p]/1400
            c = max(feasible,key=value)
            if value(c) <= 4:
                break
            cell = min(cells,key=lambda p: (DIST[pos][p], DIST[p][HOME[p]], p))
            old = f['tiles'][cell//10][cell%10]
            ops = [['DIG']] if isinstance(old,dict) else []
            if c in ANIMALS:
                ops.extend((['BUILD_COOP' if c=='GOOSE' else 'BUILD_PASTURE'],['PLACE',c,1],['FEED'],['CARE']))
            else:
                ops.extend((['PLANT',c],['WATER']))
            pickups = int(c not in r.need) + int('WHEAT' not in r.need) if c in ANIMALS else 0
            steps = len(ops)+DIST[pos][cell]+pickups+(DIST[pos][HOME[pos]] if pickups and not added else 0)
            if steps > budget:
                break
            budget -= steps
            cells.remove(cell)
            r.ops.extend((cell,op) for op in ops)
            r.length += steps
            if c in ANIMALS:
                r.need[c] += 1
                r.need['WHEAT'] += 1
                r.pickup_deadline = hour+3
                spend -= obs['market']['prices']['WHEAT']
            else:
                agent.seeds_needed[c] += 1
                agent.water_claims.add(cell)
            agent.forecast.add_project(c)
            spend -= COST[c]
            pos = cell
            added = True
        if new and added:
            spend -= FIB[len(agent.routes)-1]
            agent.routes.append(r)
            agent.hire_until = max(agent.hire_until,hour+2)
        if not added and not idle:
            break
