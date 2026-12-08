"""Online strategies for the two roles of Cache Duel."""

from bisect import bisect_right
import json
import random
import sys


class PhaseWalk:
    """A phase fits in the cache, but its successor introduces two groups.

    A witness cache can keep half the returning pages across the boundary.
    Visiting those first lets it trade them for the other half at unit cost.
    """

    def __init__(self, rng, labels, last_phase, width):
        self.rng = rng
        self.width = width
        prior = set(last_phase)
        self.core = list(prior)
        rng.shuffle(self.core)
        self.outside = self.core[:2 * width]
        self.core = self.core[2 * width:]
        self.fresh = [k for k in labels if k not in prior][:2 * width]
        self.pending = []

    def next_key(self):
        if not self.pending:
            w = self.width
            # The previous working set omits all of the entering pages.
            # Half of them are still available to the witness.
            enter = self.fresh
            self.rng.shuffle(self.core)
            self.pending = list(reversed(enter + self.core))
            pool = self.core + enter[w:]
            self.rng.shuffle(pool)
            self.fresh = self.outside
            self.outside = pool[:w] + enter[:w]
            self.core = pool[w:]
        return self.pending.pop()


class Churn:
    """Keep a cache-sized working set; a replacement costs the witness one miss."""

    def __init__(self, rng, active, labels, interval, horizon):
        self.pages = active[:]
        active_set = set(active)
        self.waiting = [k for k in labels if k not in active_set]
        rng.shuffle(self.waiting)
        self.c = len(active)
        self.index = 0
        self.reserve_index = 0
        self.interval = interval
        self.age = interval
        self.hits = 0
        self.pulses = 0
        self.misses = 0
        self.steps = 0
        self.horizon = horizon
        self.initial_burst = max(1, round(self.c / (2 * interval) ** 0.5))
        self.burst = self.initial_burst
        self.burst_index = 0
        self.wind_down = round(0.7 * self.c * interval ** 0.5)

    def request(self, hit):
        if self.steps:
            self.hits = self.hits + 1 if hit else 0
            self.misses += not hit
        self.steps += 1
        left = self.horizon - self.steps
        saturated = self.hits >= self.c - 1
        if (self.burst or self.age >= self.interval or saturated) and (
                left > self.wind_down or (saturated and left > 2 * self.c)):
            # Start with distinct recent pages. Subsequent replacements drop
            # the last request, known to be resident regardless of the policy.
            i = (self.index - 1 - self.burst_index) % self.c
            if self.burst:
                self.burst -= 1
                self.burst_index += 1
            j = self.reserve_index
            self.pages[i], self.waiting[j] = self.waiting[j], self.pages[i]
            self.reserve_index = (j + 1) % len(self.waiting)
            self.age = 0
            self.hits = 0
            self.pulses += 1
            return self.pages[i]
        k = self.pages[self.index]
        self.burst_index = 0
        self.index = (self.index + 1) % self.c
        self.age += 1
        return k


class CoveredPhases:
    """Explore a random working set and revisit pages the defender may have lost."""

    def __init__(self, rng, capacity, labels, recent, width, probes):
        self.rng = rng
        self.width = min(width, capacity, len(labels) - capacity)
        pool = list(dict.fromkeys(recent + labels))[:capacity + self.width]
        self.inside = pool[:capacity]
        self.outside = pool[capacity:]
        self.pending = []
        self.live = []
        self.used = set()
        self.probes = probes
        self.remaining = 0
        self.last = None
        self.previous = None
        self.recent_victim = None

    def next_phase(self):
        self.rng.shuffle(self.inside)
        self.rng.shuffle(self.outside)
        self.pending = self.inside[self.width:] + self.outside
        self.outside = self.inside[:self.width]
        self.inside = self.pending[:]
        self.live.clear()
        self.remaining = 0

    def request(self, hit):
        if self.last is not None:
            if not hit:
                self.used.clear()
                self.remaining = self.probes
                self.recent_victim = self.previous
            self.used.add(self.last)
        if not self.pending:
            self.next_phase()
        if self.remaining and len(self.live) > 1:
            # Between misses every observed page stays resident. Probe only
            # pages whose presence is uncertain, including likely recent victims.
            choices = [k for k in self.live if k not in self.used]
            if choices:
                self.remaining -= 1
                self.previous = self.last
                if self.recent_victim in choices and self.rng.random() < 0.65:
                    self.last = self.recent_victim
                elif self.rng.random() < 0.25:
                    self.last = choices[-1]
                else:
                    self.last = self.rng.choice(choices)
                return self.last
        self.remaining = 0
        self.previous = self.last
        self.last = self.pending.pop()
        self.live.append(self.last)
        return self.last


class Attacker:
    """Use hit feedback to choose between eviction prediction and working sets."""

    def __init__(self, capacity, universe, length, seed):
        self.c = capacity
        self.rng = random.Random(seed)
        self.labels = self.rng.sample(range(universe), universe)
        self.keys = self.labels[:capacity + 1]
        self.length = length
        self.marked = set()
        self.marking_possible = True
        self.mode = "probe"
        self.last = None
        self.recent = {}
        self.seen = dict.fromkeys(self.keys, -1)
        self.loaded = self.seen.copy()
        self.count = dict.fromkeys(self.keys, 0)
        self.resident_count = self.count.copy()
        models = ("lru", "fifo", "mru", "lifo", "lfu", "resident_lfu",
                  "low", "high", "mark_mru", "mark_lfu", "second_old", "second_new")
        self.predictions = dict.fromkeys(models)
        self.exact = list(models)
        self.credit = dict.fromkeys(models, 0.5)
        self.tested = set()
        self.guess = None
        self.mixed_steps = self.mixed_misses = self.mixed_opt = 0
        self.phase_misses = 0

    def probe(self, t, key, hit, new_phase):
        # Once filled, exactly one of our C+1 labels is missing. A miss
        # identifies the previous eviction, even after several intervening hits.
        if t > self.c + 1:
            self.exact = [name for name in self.exact
                          if (self.predictions[name] != key) == hit]
            if not hit:
                for name, hole in self.predictions.items():
                    self.credit[name] = 0.90 * self.credit[name] + (hole == key)
            if not self.exact:
                self.mixed_steps += 1
                self.mixed_misses += not hit
                self.mixed_opt += new_phase
                if self.marking_possible:
                    return False
                if self.mixed_steps >= max(12, min(40, self.c)):
                    # With C+1 labels every new marking phase is also one
                    # offline miss. Keep guessing only if these guesses pay off.
                    if (self.mixed_misses < self.mixed_steps * 0.22
                            or (self.mixed_opt + self.c * self.mixed_steps / self.length)
                            > 0.17 * self.mixed_misses):
                        return False
                    self.mixed_steps = self.mixed_misses = self.mixed_opt = 0
        if not hit and t > self.c:
            self.tested = {key}
            candidates = sorted((x for x in self.keys if x != key), key=self.seen.__getitem__)
            unmarked = [x for x in candidates if x not in self.marked] or candidates
            self.predictions = {
                "lru": candidates[0],
                "fifo": min(candidates, key=self.loaded.__getitem__),
                "mru": candidates[-1],
                "lifo": max(candidates, key=self.loaded.__getitem__),
                "lfu": min(candidates, key=self.count.__getitem__),
                "resident_lfu": min(candidates, key=self.resident_count.__getitem__),
                "low": min(candidates),
                "high": max(candidates),
                "mark_mru": unmarked[-1],
                "mark_lfu": min(unmarked, key=self.count.__getitem__),
                "second_old": candidates[min(1, self.c - 1)],
                "second_new": candidates[-min(2, self.c)],
            }
        elif hit:
            self.tested.add(key)
        self.seen[key] = t
        self.count[key] += 1
        if not hit:
            self.loaded[key] = t
            self.resident_count[key] = 0
        self.resident_count[key] += 1
        if t > self.c:
            if self.exact:
                self.guess = self.predictions[self.exact[0]]
            else:
                nominees = [name for name, hole in self.predictions.items()
                            if hole not in self.tested]
                if not nominees:
                    return False
                self.guess = self.predictions[max(nominees, key=self.credit.__getitem__)]
        return True

    def begin_phases(self, t):
        c = self.c
        # Expected marking misses with l clean pages: l*(1+H_c-H_l).
        # The witness misses l/2 times per phase, plus the cold start.
        harmonics = [0.0]
        for i in range(1, c + 1):
            harmonics.append(harmonics[-1] + 1 / i)
        cold = c * c / max(1, self.length - t)
        widths = range(1, min(c // 2, (len(self.labels) - c) // 2) + 1)
        w = min(widths, key=lambda w: (cold + w) /
                (cold + 2 * w * (1 + harmonics[c] - harmonics[2 * w])))
        self.phase = PhaseWalk(self.rng, self.labels, self.marked, w)
        self.mode = "phase"
        self.phase_start = t
        self.phase_width = w
        self.phase_misses = 0

    def begin_cover(self, t, recent):
        c = self.c
        left = max(1, self.length - t)
        width = max(1, round(0.68 * c * (c / left) ** 0.5))
        probes = min(c, max(4, round(min(2 * c / (1 + width), left / (2 * c * width)))))
        self.cover = CoveredPhases(self.rng, c, self.labels, recent, width, probes)
        self.mode = "cover"

    def request(self, t, last_hit):
        if self.last is not None:
            k = self.last
            self.recent.pop(k, None)
            self.recent[k] = None
            if len(self.recent) > self.c:
                del self.recent[next(iter(self.recent))]
            new_phase = k not in self.marked and len(self.marked) == self.c
            if k in self.marked:
                if not last_hit:
                    self.marking_possible = False
            else:
                if len(self.marked) == self.c:
                    if last_hit:
                        self.marking_possible = False
                    self.marked.clear()
                self.marked.add(k)
            if self.mode == "probe" and not self.probe(t, k, last_hit, new_phase):
                self.mode = "align"
            if self.mode in ("align", "phase") and not self.marking_possible:
                active = list(self.recent)
                interval = max(1, self.c // 3, self.length // self.c)
                self.churn = Churn(self.rng, active, self.labels, interval, self.length - t)
                self.mode = "churn"
            if self.mode == "align" and len(self.marked) == self.c:
                if min(self.c, len(self.labels) - self.c) >= 2:
                    self.begin_phases(t)
            elif self.mode == "phase":
                self.phase_misses += not last_hit
                elapsed = t - self.phase_start
                if elapsed >= 7 * self.c and elapsed % self.c == 0:
                    if self.phase_misses < 2.6 * self.phase_width * elapsed / self.c:
                        self.begin_cover(t, list(self.marked))
            if self.mode == "churn":
                p = self.churn
                completed = p.pulses - p.initial_burst
                if (p.steps >= 3 * self.c and completed >= 5
                        and p.misses + 7 < min(3.0, self.c * 0.4) * (completed + 1)):
                    self.begin_cover(t, p.pages)

        if self.mode == "probe":
            k = self.keys[t] if t <= self.c else self.guess
        elif self.mode == "churn":
            k = self.churn.request(last_hit)
        elif self.mode == "phase":
            k = self.phase.next_key()
        elif self.mode == "cover":
            k = self.cover.request(last_hit)
        else:
            k = self.keys[t % len(self.keys)]
        self.last = k
        return k


class RequestForecast:
    """Find a continuation in the observed trace, or follow learned successors."""

    def __init__(self, capacity, universe):
        self.trace = []
        self.at = [[] for _ in range(universe)]
        self.anchor = -1
        self.strength = 0
        self.skipped = False
        self.edges = {}
        self.conditional = {}
        self.prev_hit = False
        self.horizon = 2 * capacity + 2
        self.lags = [0.0] * (12 * capacity + 2)
        self.best_lag = 1
        self.weight = 1.0
        self.growth = 2 ** (1 / (2 * capacity))
        self.mass = 0.0

    @staticmethod
    def train(table, context, key):
        record = table.get(context)
        if record is None:
            table[context] = [key, 1]
        elif record[0] == key:
            record[1] = min(record[1] + 1, 8)
        elif record[1] <= 1:
            record[:] = [key, 1]
        else:
            record[1] -= 2

    def observe(self, t, key, hit):
        trace = self.trace
        if t:
            prev = trace[-1]
            self.train(self.edges, prev, key)
            self.train(self.conditional, 2 * prev + self.prev_hit, key)
        self.prev_hit = hit
        source = self.anchor + 1
        positions = self.at[key]
        self.mass += self.weight
        for pos in reversed(positions[-8:]):
            lag = t - pos
            if lag >= len(self.lags):
                break
            self.lags[lag] += self.weight
            if self.lags[lag] > self.lags[self.best_lag]:
                self.best_lag = lag
        self.weight *= self.growth
        if self.weight > 1e45:
            self.lags = [x / self.weight for x in self.lags]
            self.mass /= self.weight
            self.weight = 1.0
        if self.strength and source < t and trace[source] == key:
            self.anchor = source
            self.strength = min(32, self.strength + 1)
            self.skipped = False
        else:
            best, anchor = 0, -1
            for pos in reversed(positions[-5:]):
                length = 1
                while (length < 16 and pos >= length
                       and trace[pos - length] == trace[t - length]):
                    length += 1
                if length > best:
                    best, anchor = length, pos
                    if best == 16:
                        break
            if best < 3 and self.strength >= 5 and not self.skipped:
                # A one-off insertion need not break a recognizable scan.
                self.strength //= 2
                self.skipped = True
            else:
                self.strength, self.anchor = best, anchor
                self.skipped = False
        trace.append(key)
        positions.append(t)

    def graph_order(self, key, hit):
        ranks = {}
        for ahead in range(1, self.horizon + 1):
            edge = self.conditional.get(2 * key + hit)
            fallback = self.edges.get(key)
            if edge is None or edge[1] < 2:
                edge = fallback
            if edge is None or edge[1] < 2:
                break
            key = edge[0]
            if key in ranks:
                break
            ranks[key] = ahead
            # Until the first future miss, each feedback will be a hit.
            hit = True
        return ranks

    def victim(self, cache, key, hit, t, fallback):
        graph = self.graph_order(key, hit)
        if self.strength < 3:
            if not graph:
                return fallback(cache)
            unknown = cache - graph.keys()
            return fallback(unknown) if unknown else max(cache, key=graph.__getitem__)
        start = self.anchor
        limit = t - start + 1
        latest = -1
        choices = []
        for k in cache:
            times = self.at[k]
            i = bisect_right(times, start)
            ahead = times[i] - start if i < len(times) else limit
            if self.skipped and k in graph:
                ahead = min(ahead, graph[k])
            if ahead > latest:
                choices = [k]
                latest = ahead
            elif ahead == latest:
                choices.append(k)
        return choices[0] if len(choices) == 1 else fallback(choices)

    def periodic_victim(self, cache, t, fallback):
        lag = self.best_lag
        if self.lags[lag] < self.mass * 0.30 or t < lag:
            return fallback(cache)
        # A majority at a given position in the cycle filters out isolated
        # scan insertions without changing the predicted order elsewhere.
        trace = self.trace
        undated = set(cache)
        last = None
        for i in range(t - lag + 1, t + 1):
            k = trace[i]
            if i >= 2 * lag and trace[i - lag] == trace[i - 2 * lag]:
                k = trace[i - lag]
            if k in undated:
                undated.remove(k)
                last = k
        return fallback(undated) if undated else last


class Defender:
    """Score shadow caches on the same requests and follow a successful policy."""

    def __init__(self, capacity, universe, length, seed):
        self.c = capacity
        self.rng = random.Random(seed)
        self.cache = set()
        policies = ("mru", "forecast", "bounded_mru", "period", "renewal",
                    "lru", "frequency", "cold_scan", "mark")
        self.caches = {name: set() for name in policies}
        self.loss = dict.fromkeys(policies, 0.0)
        self.leader = "mru"
        self.marked = set()
        self.frequency = [0.0] * universe
        self.last = [-1] * universe
        self.unit = 1.0
        self.growth = 2 ** (1 / (8 * capacity))
        self.decay = 0.5 ** (1 / (12 * capacity))
        self.model = RequestForecast(capacity, universe)
        self.scan_page = [False] * universe
        self.scan_last = None
        self.scan_delta = 0
        self.scan_count = 0
        self.stream_evidence = 0
        self.last_stream = -1
        self.block = set()
        self.previous_block = set()
        self.equal_blocks = 0
        self.in_permutation = False
        self.reuse = [[] for _ in range(universe)]

    def check_block(self, t, key):
        if t % (self.c + 1) == 0:
            if self.block == self.previous_block and len(self.block) == self.c + 1:
                self.equal_blocks += 1
            else:
                self.equal_blocks = 0
            self.previous_block, self.block = self.block, set()
            self.in_permutation = (len(self.previous_block) == self.c + 1
                                   and (t == self.c + 1 or self.equal_blocks >= 2))
        if key in self.block or key not in self.previous_block:
            self.in_permutation = False
        self.block.add(key)

    def renewal_victim(self, cache, t):
        # Estimate the remaining wait, conditioning each page's observed
        # reuse intervals on the time it has already spent idle.
        best, victim = -1.0, None
        c = self.c
        for k in cache:
            age = t - self.last[k]
            gaps = self.reuse[k]
            if not gaps:
                wait = 2.5 * c + min(age, 5 * c) * 0.3
            else:
                surviving = [gap for gap in gaps if gap > age]
                if surviving:
                    wait = (sum(surviving) - len(surviving) * age
                            + 0.3 * c) / (len(surviving) + 0.3)
                else:
                    wait = min(10 * c, age * 1.3 + gaps[-1] * 0.45)
            if wait > best:
                best, victim = wait, k
        return victim

    def mark_stream(self, key, t):
        age = t - self.last[key]
        if self.last[key] >= 0 and age < 3 * self.c:
            if age < self.c:
                self.scan_page[key] = False
            return
        prev = self.scan_last
        if prev is not None:
            delta = key - prev
            if delta == self.scan_delta:
                self.scan_count += 1
            else:
                self.scan_delta, self.scan_count = delta, 1
                self.stream_evidence = max(0, self.stream_evidence - 3)
            if self.scan_count >= 3 and delta:
                self.stream_evidence = min(15, self.stream_evidence + 2)
                self.last_stream = t
                self.scan_page[key] = self.scan_page[prev] = True
                if self.scan_count == 3:
                    self.scan_page[prev - delta] = self.scan_page[prev - 2 * delta] = True
        self.scan_last = key

    def step(self, t, key, hit, need_evict):
        marked = self.marked
        if len(marked) == self.c and key not in marked:
            marked.clear()
        recency = self.last
        freq = self.frequency
        self.check_block(t, key)
        self.model.observe(t, key, hit)
        self.mark_stream(key, t)

        def bounded(pages):
            least = min(pages, key=recency.__getitem__)
            if t - recency[least] > 1.55 * self.c:
                return least
            return max(pages, key=recency.__getitem__)

        for name, cache in self.caches.items():
            missing = key not in cache
            self.loss[name] = self.loss[name] * self.decay + missing
            if not missing:
                continue
            if len(cache) == self.c:
                if name == "mru":
                    evict = max(cache, key=recency.__getitem__)
                elif name == "bounded_mru":
                    evict = bounded(cache)
                elif name == "forecast":
                    evict = self.model.victim(cache, key, hit, t, bounded)
                elif name == "period":
                    evict = self.model.periodic_victim(cache, t, bounded)
                elif name == "renewal":
                    evict = self.renewal_victim(cache, t)
                elif name == "lru":
                    evict = min(cache, key=recency.__getitem__)
                elif name == "frequency":
                    evict = min(cache, key=freq.__getitem__)
                elif name == "cold_scan":
                    # Reserve space for frequently reused pages. A cold scan
                    # takes turns in the remaining slots, in reverse recency.
                    thin = [k for k in cache if self.scan_page[k]]
                    if not thin:
                        thin = [k for k in cache if freq[k] < 1.75 * self.unit]
                    evict = max(thin, key=recency.__getitem__) if thin else min(cache, key=freq.__getitem__)
                else:
                    evict = self.rng.choice(tuple(cache - marked))
                cache.remove(evict)
            cache.add(key)
        marked.add(key)
        choice = min(self.loss, key=self.loss.__getitem__)
        if self.in_permutation:
            self.leader = "mru"
        elif self.stream_evidence >= 6 and t - self.last_stream < max(24, 2 * self.c):
            self.leader = "cold_scan"
        elif choice != self.leader:
            # Switching between policies with very different cache contents
            # can cost several extra misses while the real cache catches up.
            transfer = len(self.cache - self.caches[choice])
            if self.loss[choice] + 0.45 + 0.35 * transfer < self.loss[self.leader]:
                self.leader = choice
        victim = None
        if not hit:
            if need_evict:
                outside = self.cache - self.caches[self.leader]
                victim = min(outside, key=freq.__getitem__)
                self.cache.remove(victim)
            self.cache.add(key)
        if self.last[key] >= 0:
            gaps = self.reuse[key]
            gaps.append(t - self.last[key])
            if len(gaps) > 6:
                del gaps[0]
        self.last[key] = t
        self.frequency[key] += self.unit
        self.unit *= self.growth
        if self.unit > 1e50:
            self.frequency = [f / self.unit for f in self.frequency]
            self.unit = 1.0
        return victim


def main():
    first = sys.stdin.buffer.readline()
    if not first:
        return
    init = json.loads(first)
    attack = init["role"] == "attacker"
    policy = (Attacker if attack else Defender)(
        init["cache_size"], init["universe"], init["length"], init["seed"]
    )
    out = sys.stdout
    out.write("{}\n")
    out.flush()
    for line in sys.stdin.buffer:
        msg = json.loads(line)
        if msg.get("end"):
            out.write("{}\n")
            out.flush()
            break
        if attack:
            k = policy.request(msg["t"], msg["last_hit"])
            out.write('{"key":%d}\n' % k)
        else:
            e = policy.step(msg["t"], msg["key"], msg["hit"], msg["need_evict"])
            out.write("{}\n" if e is None else '{"evict":%d}\n' % e)
        out.flush()


if __name__ == "__main__":
    main()
