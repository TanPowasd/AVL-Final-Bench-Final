"""Bound each worker's route by the hours available, including supply pickups."""
from collections import Counter
from math import atan2, pi


BARN = (44, 45, 54, 55)
DIST = [[abs(a % 10 - b % 10) + abs(a // 10 - b // 10) for b in range(100)] for a in range(100)]
HOME = [min(BARN, key=lambda q: DIST[p][q]) for p in range(100)]
BEARING = [atan2(p // 10 - 4.5, p % 10 - 4.5) for p in range(100)]
FIB = (1, 1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610, 987, 1597)
CREW_COST = 3.2


def walk(p, q):
    if p % 10 != q % 10:
        return ['EAST' if p % 10 < q % 10 else 'WEST']
    return ['SOUTH' if p < q else 'NORTH']


class Job:
    def __init__(self, cell, ops, value, early=0):
        self.cell = cell
        self.ops = ops
        self.value = value
        self.early = early
        self.load = Counter()
        for op in ops:
            name = op[0]
            if name == 'FEED':
                self.load['WHEAT'] += 1
            elif name == 'FERTILIZE':
                self.load['FERTILIZER'] += 1
            elif name == 'PLACE':
                self.load[op[1]] += 1


class Route:
    def __init__(self, spawn, hours):
        self.spawn = spawn
        self.hours = hours
        self.length = 0
        self.jobs = []
        self.need = Counter()
        self.ops = []
        self.index = 0
        self.value = 0
        self.pickup_deadline = 5

    def finalize(self):
        priority = [j for j in self.jobs if j.early >= 7]
        self.ops = []
        if priority:
            p = self.spawn
            while priority:
                j = min(priority, key=lambda j: DIST[p][j.cell])
                priority.remove(j)
                stop = j.ops.index(['HARVEST']) + 1
                self.ops.extend((j.cell, op) for op in j.ops[:stop])
                p = j.cell
            self.ops.append((HOME[p], ['UNLOAD']))
        for j in self.jobs:
            start = j.ops.index(['HARVEST']) + 1 if j.early >= 7 else 0
            self.ops.extend((j.cell, op) for op in j.ops[start:])
        balance = 0
        required = 0
        for cell, op in self.ops:
            if op[0] == 'FERTILIZE':
                balance -= 1
                required = max(required, -balance)
            elif op[0] == 'COLLECT_FERTILIZER':
                balance += 1
        if required:
            self.need['FERTILIZER'] = required
        else:
            self.need.pop('FERTILIZER', None)


def allocate(ordered, day, cap, congestion):
    last = day == 29
    routes = [Route(BARN[0], 22 if congestion else 23)]
    for job in ordered:
        p = job.cell
        best = None
        for k in range(min(cap + 1, len(routes) + 1)):
            new = k == len(routes)
            route = Route(BARN[k % 4], 22 - (1 if k >= 7 else 0) - congestion) if new else routes[k]
            added = len(job.ops) + sum(item not in route.need for item in job.load)
            if job.early >= 7 and not any(j.early >= 7 for j in route.jobs):
                added += 2 + DIST[p][HOME[p]]
            js = route.jobs
            best_pos = None
            for i in range(len(js) + 1):
                prev = js[i-1].cell if i else route.spawn
                travel = DIST[prev][p]
                if i < len(js):
                    nxt = js[i].cell
                    travel += DIST[p][nxt] - DIST[prev][nxt]
                elif last:
                    travel += DIST[p][HOME[p]] - (DIST[prev][HOME[prev]] if js else 0)
                    if not js:
                        travel += 1
                delta = added + travel
                if route.length + delta > route.hours:
                    continue
                # Collect early marketable harvests near the beginning of a route.
                rank = delta - job.early * (len(js) - i) * 0.17
                if best_pos is None or rank < best_pos[0]:
                    best_pos = rank, delta, i
            if best_pos is None:
                continue
            rank, delta, i = best_pos
            cost = rank + route.length * 0.085
            if new:
                cost += 0.55 + min(11, FIB[k-1] / 11)
            if best is None or cost < best[0]:
                best = cost, k, route, delta, i
        if best is not None:
            _, k, route, delta, i = best
            if k == len(routes):
                routes.append(route)
            route.jobs.insert(i, job)
            route.need.update(job.load)
            route.length += delta
            route.value += job.value
    return routes


def distribute(jobs, day, money, contested=False):
    if not jobs:
        return [Route(BARN[0], 23)]
    cap = (14 if contested else 15) if day > 6 else (8 if day == 0 else 13)
    while cap > 3 and sum(FIB[:cap]) > max(12, money * (0.34 if day < 4 else 0.23)):
        cap -= 1
    congestion = int(len(jobs) >= 45)
    best = None
    best_score = -1e10
    orders = [sorted(jobs, key=lambda j: j.value / (len(j.ops) + 1) ** 0.58 + DIST[j.cell][HOME[j.cell]] * 2.5, reverse=True),
              sorted(jobs, key=lambda j: (DIST[j.cell][HOME[j.cell]], len(j.ops), j.value), reverse=True)]
    if len(jobs) >= 18:
        for offset in (0, pi/2, pi, 3*pi/2):
            orders.append(sorted(jobs, key=lambda j: ((BEARING[j.cell] + offset) % (2*pi), -DIST[j.cell][HOME[j.cell]])))
        for axis in (0, 1):
            def strip(j):
                x, y = j.cell % 10, j.cell // 10
                if axis:
                    x, y = y, x
                return x//2, y if x//2 % 2 else -y, x
            orders.append(sorted(jobs, key=strip))
    for order in orders:
        routes = allocate(order, day, cap, congestion)
        while routes:
            score = sum(r.value for r in routes) - sum(FIB[:len(routes)-1]) * (1.6 if day < 6 else CREW_COST if contested else 1.0)
            score -= sum(r.length for r in routes) * 0.25
            if score > best_score:
                best, best_score = routes[:], score
            routes.pop()
    for r in best:
        r.finalize()
    return best
