"""Detect independent cyclic scans and estimate wall-clock reuse in each scan."""


class InterleavedRings:
    def __init__(self, c):
        self.c = c
        self.member = {}
        self.head = []
        self.cost = []
        self.length = []
        self.next_fit = 3 * c
        self.errors = self.observed = 0

    def fit(self, history):
        c = self.c
        sample = history[-24*c:]
        q = len(sample)
        self.member = {}
        self.head = []
        self.cost = []
        self.length = []
        self.errors = self.observed = 0
        unique = set(sample)
        if not c < len(unique) <= 3*c:
            return
        votes = {k: {} for k in unique}
        for i in range(2,q):
            y = sample[i]
            for x, w in ((sample[i-1],3), (sample[i-2],1)):
                if x != y:
                    row = votes[x]
                    row[y] = row.get(y,0) + w
        edges = {x: max(row,key=row.get) for x,row in votes.items() if row}
        visited = set()
        groups = []
        for x in edges:
            if x in visited:
                continue
            stack, index = [], {}
            while x in edges and x not in visited:
                visited.add(x)
                index[x] = len(stack)
                stack.append(x)
                x = edges[x]
            if x in index and len(stack)-index[x] >= 3:
                groups.append(stack[index[x]:])
        if len(groups) < 2:
            return
        recent = sample[-10*c:]
        covered = 0
        for group in groups:
            pos = {k:i for i,k in enumerate(group)}
            trail = [pos[k] for k in recent if k in pos]
            n = len(group)
            right = sum(b == (a+1)%n for a,b in zip(trail,trail[1:]))
            if len(trail) < 2*n or right < .92*(len(trail)-1):
                continue
            j = len(self.head)
            self.member.update({k:(j,p) for k,p in pos.items()})
            self.head.append(trail[-1])
            self.length.append(n)
            self.cost.append(len(recent)/len(trail))
            covered += len(trail)
        if len(self.head)<2 or covered < .86*len(recent):
            self.member = {}

    def observe(self, key, history):
        if len(history) >= self.next_fit:
            self.fit(history)
            self.next_fit = len(history) + (2*self.c if self.member else 3*self.c)
        elif self.member:
            loc = self.member.get(key)
            self.observed += 1
            if loc is not None:
                j,p = loc
                self.errors += p != (self.head[j]+1)%self.length[j]
                self.head[j] = p
            else:
                self.errors += 1
            if self.errors > 2 + .16*self.observed:
                self.member = {}

    def victim(self, cache, key, hit, t, fallback):
        if not self.member:
            return None
        m = self.member
        def delay(k):
            loc = m.get(k)
            if loc is None:
                return 1e8
            j,p = loc
            dist = (p-self.head[j]-1)%self.length[j]+1
            return dist*self.cost[j]
        return max(cache,key=delay)


from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"submissions"))
import cache_duel as base

class Defender(base.Defender):
    def __init__(self,*args):
        super().__init__(*args)
        ring = InterleavedRings(self.c)
        observe, victim = self.model.observe, self.model.victim
        def combined(t,key,hit):
            observe(t,key,hit)
            ring.observe(key,self.model.trace)
        def forecast(cache,key,hit,t,fallback):
            v=ring.victim(cache,key,hit,t,fallback)
            return victim(cache,key,hit,t,fallback) if v is None else v
        self.model.observe = combined
        self.model.victim = forecast
