"""Estimate the scaling law from experiments and allocate a finite training budget."""

import math


DOMAINS = ("web", "code", "math", "books", "science", "dialog", "multiling", "synth", "distill")
WEIGHTS = (.158, .159, .159, .098, .116, .155, .155)
SPECIAL = {(2, 1): .55, (5, 6): .45, (4, 3): .40,
           (5, 0): .30, (2, 4): .30, (1, 0): .175}
TRANSFER = [[1.0 if i == j else .325 if j == 7 else .50 if j == 8
             else SPECIAL.get((i, j), .07) for j in range(9)] for i in range(7)]


def clip(x, lo, hi):
    return min(hi, max(lo, x))


def weighted(values):
    return sum(x * w for x, w in zip(values, WEIGHTS))


def sigmoid(x):
    return 1.0 / (1.0 + math.exp(-clip(x, -40, 40)))


def line_fit(xs, ys):
    xm, ym = sum(xs) / len(xs), sum(ys) / len(ys)
    slope = sum((x - xm) * (y - ym) for x, y in zip(xs, ys)) / sum((x - xm) ** 2 for x in xs)
    offset = ym - slope * xm
    return slope, sum((y - offset - slope * x) ** 2 for x, y in zip(xs, ys))


class Science:
    def __init__(self, init):
        info = {d["name"]: d for d in init["domains"]}
        self.u = [info[d]["public_b"] for d in DOMAINS[:8]] + [0.]
        self.q = [clip((info[d]["q_hint"] + clip(info[d]["q_hint"], .8, 1.2)) / 2,
                       .52, 1.48) for d in DOMAINS[:8]] + [.85]
        self.c = [.06] * 7 + [0., 0.]
        self.base_u = self.u[:]
        self.base_q = self.q[:]
        self.hints = [info[d]["q_hint"] for d in DOMAINS[:7]]
        self.transfer = [row[:] for row in TRANSFER]
        self.domain_losses = {}
        self.doses = (2., 18., 162.)
        self.alpha, self.beta, self.A, self.B = .34, .30, .45, 1.2
        self.eta = .00182
        self.E = 1.8
        self.measure = {}
        self.probes = {}
        self.offset = 0.0
        self.ref = (0., 1.)
        self.recalibrate()

    def experiments(self):
        uniform = {d: 1 for d in DOMAINS[:7]}
        # Each group varies just one quantity, so the seven intrinsic losses cancel.
        designs = [(.025, 1.), (.2, 1.), (1.6, 1.), (12.8, 1.), (75., 1.),
                   (.2, .14), (.2, 7.), (.2, 45.), (.2, 220.)]
        designs += [(.2, 1.)] * 3
        runs = []
        for i, (n, d) in enumerate(designs):
            name = "probe" + str(i)
            lr = .000032 if i in (9, 10) else .00119
            self.probes[name] = (n, d, lr)
            cards = max(4, min(360, math.ceil(300 * n * d / 15)))
            runs.append(dict(name=name, params_b=n, tokens_b=d, mix=uniform,
                             lr=lr * n ** -.3, sched="const", batch=(cards + 1) // 2,
                             ckpt_every=3, gpus={"G1": cards}))
        return runs

    def fit(self):
        def mean(i):
            return weighted(self.measure["probe" + str(i)])
        low = (mean(9) + mean(10)) * .5
        high = (mean(1) + mean(11)) * .5
        span = math.log(.00119 / .000032)
        self.eta = clip(math.sqrt(.00119 * .000032) * math.exp((low - high) / (.16 * span)),
                        .0012, .0028) * .985
        ns = [.025, .2, 1.6, 12.8, 75.]
        nloss = [mean(0), high, mean(2), mean(3), mean(4)]
        best = float("inf")
        for i in range(25):
            a = .28 + i * .005
            coef, err = line_fit([n ** -a for n in ns], nloss)
            err += .000035 * ((a - .34) / .036) ** 2
            err += .000070 * ((coef - .45) / .13) ** 2
            if err < best:
                best, self.alpha, self.A = err, a, clip(coef, .30, .60)
        ds = [.14, 1., 7., 45., 220.]
        dloss = [mean(5), high, mean(6), mean(7), mean(8)]
        mix = [1 / 7] * 7 + [0., 0.]
        de = [self.effective(d, mix, self.base_u, self.base_q) for d in ds]
        best = float("inf")
        for i in range(26):
            b = .25 + i * .004
            xs = [weighted([max(.01, v) ** -b for v in row]) for row in de]
            coef, err = line_fit(xs, dloss)
            err += .00006 * ((b - .30) / .030) ** 2
            if err < best:
                best, self.beta, self.B = err, b, clip(coef, .90, 1.50)
        lr_pen = .08 * math.log(.00119 / self.eta) ** 2
        self.E = clip(mean(8) - self.A * .2 ** -self.alpha - lr_pen -
                      self.B * weighted([v ** -self.beta for v in de[-1]]), 1.40, 2.20)
        self.recalibrate()

    def domain_experiments(self, phase):
        d = self.doses[phase]
        cards = math.ceil(300 * .06 * d / 12)
        return [dict(name=f"domain-{phase}-{j}", params_b=.06, tokens_b=d,
                     mix={key: 1.}, lr=.00119 * .06 ** -.3, sched="const",
                     batch=max(1, (cards + 1) // 2), ckpt_every=4, gpus={"G1": cards})
                for j, key in enumerate(DOMAINS[:7])]

    def fit_domains(self):
        # Three doses of one domain isolate its transfer to every evaluation
        # domain. Ratios to its own diagonal cancel the unknown data quality.
        volumes, losses = [], []
        for j in range(7):
            u = self.base_u[j]
            volumes.append([-4 * u * math.expm1(-dose / (4 * u)) for dose in self.doses])
            losses.append([self.domain_losses[f"domain-{phase}-{j}"] for phase in range(3)])
        prior = self.beta
        best = float("inf")
        for i in range(26):
            b = .25 + .004 * i
            err = .00010 * ((b - prior) / .018) ** 2
            for es, ls in zip(volumes, losses):
                x, y, z = (v ** -b for v in es)
                first, second, third = (weighted(v) for v in ls)
                err += ((first - second) / max(.15, first - third) - (x - y) / (x - z)) ** 2
            if err < best:
                best, self.beta = err, b
        diagonals = []
        for j, (es, ls) in enumerate(zip(volumes, losses)):
            xs = [v ** -self.beta for v in es]
            slopes = [line_fit(xs, [row[i] for row in ls])[0] for i in range(7)]
            diag = max(.1, slopes[j])
            diagonals.append(diag)
            for i in range(7):
                if i == j:
                    continue
                mid = TRANSFER[i][j]
                half = .15 if (i, j) in ((2, 1), (5, 6)) else .075 if (i, j) == (1, 0) else .10 if (i, j) in SPECIAL else .05
                estimate = (diag / max(.1, slopes[i])) ** (1 / self.beta)
                self.transfer[i][j] = .80 * clip(estimate, mid - half, mid + half) + .20 * mid
        coeffs = sorted(v * q ** self.beta for v, q in zip(diagonals, self.base_q))
        self.B = clip(.25 * self.B + .75 * sum(coeffs[1:-1]) / 5, .9, 1.5)
        for j, (hint, diag) in enumerate(zip(self.hints, diagonals)):
            inferred = clip((self.B / diag) ** (1 / self.beta), max(.50, hint - .30), min(1.50, hint + .30))
            self.base_q[j] = self.q[j] = .80 * inferred + .20 * self.q[j]
        self.recalibrate()

    def effective(self, d, fractions, units, quality):
        eff = [(-4 * u * math.expm1(-d * f / (4 * u)) * q) if u and f else 0.
               for u, q, f in zip(units, quality, fractions)]
        return [sum(x * y for x, y in zip(row, eff)) for row in self.transfer]

    def term(self, n, d, fractions, units, quality):
        de = self.effective(d, fractions, units, quality)
        return self.A * n ** -self.alpha + self.B * weighted([max(.01, v) ** -self.beta for v in de])

    def recalibrate(self):
        uniform = [1 / 7] * 7 + [0., 0.]
        small = self.term(20., 400., uniform, self.base_u, self.base_q)
        big = self.term(300., 6000., uniform, self.base_u, self.base_q)
        slope = max(.027, (small - big) / 3.12)
        self.ref = (small - 1.3863 * slope, slope)

    def mix(self, d, consumed=None):
        # Greedy marginal allocations for a concave utility in nine data pools.
        # The caps stay strictly inside the distillation and synthetic limits.
        chunks = 90
        counts = [0] * 9
        caps = [chunks] * 7 + [26, 8]
        consumed = consumed or [0.] * 9
        already = sum(consumed)
        remaining = max(.001, d - already)
        initial = []
        gain = []
        decay = []
        for u, q, trained in zip(self.u, self.q, consumed):
            age = math.exp(-trained / (4 * u)) if u else 0.
            factor = math.exp(-remaining / (chunks * 4 * u)) if u else 0.
            decay.append(factor)
            initial.append(4 * u * (1 - age) * q)
            gain.append(4 * u * (1 - factor) * q * age)
        de = [.1 + sum(a * b for a, b in zip(row, initial)) for row in self.transfer]
        for _ in range(chunks):
            marg = [w * x ** (-1 - self.beta) for w, x in zip(WEIGHTS, de)]
            priority = [gain[j] * sum(marg[i] * self.transfer[i][j] for i in range(7))
                        if counts[j] < caps[j] and (j not in (0, 3) or counts[0] + counts[3] < 44)
                        else -1. for j in range(9)]
            j = max(range(9), key=priority.__getitem__)
            for i in range(7):
                de[i] += self.transfer[i][j] * gain[j]
            counts[j] += 1
            gain[j] *= decay[j]
        return [v / chunks for v in counts]

    def estimate(self, n, d, mix, algo, bonus=.03):
        term = self.term(n * algo, max(.01, d), mix, self.u, self.q)
        term = term * (1 - bonus) - self.E * bonus
        return sigmoid((self.ref[0] - term) / self.ref[1] + self.offset)

    def data_value(self, deal, d, base_mix, revenue):
        # Compare the same training plan with and without the new unique data.
        # A pool with low quality or ample coverage can be worth very little.
        j = DOMAINS.index(deal["domain"])
        units, quality = self.u[j], self.q[j]
        amount = deal["tokens_b"]
        hint = clip(deal["q_hint"], .6, 1.5)
        before = self.term(1., d, base_mix, self.u, self.q)
        self.u[j] += amount
        self.q[j] = (units * quality + amount * hint) / self.u[j]
        after = self.term(1., d, self.mix(d), self.u, self.q)
        self.u[j], self.q[j] = units, quality
        # Convert a marginal loss improvement to expected capability near a
        # strong commercial release, then to recurring earnings and R&D value.
        capability = .095 * max(0., before - after) / self.ref[1]
        return capability * (25000 + 70 * min(650, revenue))

    def size(self, work, algo, stage):
        # Penalize serving cost most heavily on the intermediate commercial models.
        penalty = (.011, .012, .010, .004)[min(3, stage)]
        budget = work / 300.
        center = max(1.5, 9.0 * (work / 2.1e6) ** .45)
        best = None
        for i in range(-5, 6):
            n = round(clip(center * 1.21 ** i, .5, 700), 2)
            d = budget / n
            mix = self.mix(d)
            loss = self.term(n * algo, d, mix, self.u, self.q) + penalty * math.log(n)
            if best is None or loss < best[0]:
                best = (loss, n, d, mix)
        return best[1:]
