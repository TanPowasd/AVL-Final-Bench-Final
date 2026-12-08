#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O3")
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;
using Count = uint64_t;
static constexpr Count unit = 1ULL << 40;

// Positive numbers with a 41-bit significand and a large binary exponent.
// The judge recounts the selected program. Only the ordering is needed here.
static inline Count plusCount(Count a, Count b) {
    if ((a | b) < unit) return a + b;
    if (a < b) swap(a, b);
    unsigned ea = unsigned(a >> 40) - 1;
    unsigned eb = b < unit ? 0 : unsigned(b >> 40) - 1;
    unsigned gap = ea - eb;
    if (gap > 41) return a;
    Count sum = (unit | (a & (unit - 1))) +
                ((b < unit ? b : unit | (b & (unit - 1))) >> gap);
    if (sum >= 2 * unit) { sum >>= 1; ++ea; }
    return (Count(ea) << 40) + sum;
}

static double logCount(Count v) {
    if (v < 2 * unit) return log2(double(v) + 1.);
    return double((v >> 40) - 1) + log2(double(unit | (v & (unit - 1))));
}

// Tree and reducer IDs are narrow sequential integers. Structural
// signatures use the separate full-width mix below.
static inline uint32_t internHash(uint32_t a,uint32_t b) {
    return uint32_t(((uint64_t(a)<<32 | b)*0xd6e8feb86659fd93ULL)>>32);
}
static inline uint32_t hashPair(uint32_t a, uint32_t b) {
    uint64_t x = uint64_t(a + 1) * 0x9e3779b185ebca87ULL +
                 uint64_t(b + 1) * 0xc2b2ae3d27d4eb4fULL;
    x ^= x >> 29;
    x *= 0x165667b19e3779f9ULL;
    return uint32_t(x >> 32);
}

struct Random {
    uint64_t x = 0x217adc6422398b17ULL;
    uint32_t next() {
        x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
        return uint32_t((x * 2685821657736338717ULL) >> 32);
    }
    int pick(int n) { return int((uint64_t(next()) * n) >> 32); }
};

struct Rules {
    int arity[2], result[2], copies[2]{}, occurrences[2][4]{};
    vector<pair<int, int>> ops[2];
    int read(int h, const string& s, int& pos) {
        char c = s[pos++];
        if (c == 'S' || c == 'K') return 4 + (c == 'K');
        if (c != '(') { ++occurrences[h][c - '0']; return c - '0'; }
        int a = read(h, s, pos), b = read(h, s, pos);
        ++pos;
        int slot = int(ops[h].size()) + 6;
        ops[h].push_back({a, b});
        return slot;
    }
};

struct Program {
    int l = -1, r = -1, size = 1, cache = -1, epoch = -1;
    int level = -1;
    int foldedEpoch = -1, foldedNode = -1;
    bool required = false;
    bool certified = false;
    unsigned char explored = 0;
    unsigned char holes = 0;
    unsigned char ones = 0;
    bool probed = false;
    uint32_t normalKey = 0;
    float score = -1, volume = 0;
    bool noHead = false, noNormal = false;
};

struct Syntax {
    static constexpr int maxTrees = 1550000;
    vector<Program> tree;
    vector<int> table;
    int requirement = -1;
    uint64_t created = 0;
    Syntax() : table(1 << 19) {
        tree.reserve(maxTrees);
        tree.resize(3);
        tree[1].ones = 1;
        tree[2].holes = 1;
    }
    int app(int a, int b) {
        if (a < 0 || b < 0) return -1;
        unsigned p = internHash(a, b) & (table.size() - 1);
        while (int id = table[p]) {
            if (tree[id].l == a && tree[id].r == b) return id;
            p = (p + 1) & (table.size() - 1);
        }
        if (int(tree.size()) >= maxTrees) return -1;
        if (tree.size()*3 >= table.size()*2) {
            table.assign(table.size()*2,0);
            for (int i=3;i<int(tree.size());++i) {
                unsigned slot=internHash(tree[i].l,tree[i].r)&(table.size()-1);
                while (table[slot]) slot=(slot+1)&(table.size()-1);
                table[slot]=i;
            }
            p=internHash(a,b)&(table.size()-1);
            while (table[p]) p=(p+1)&(table.size()-1);
        }
        int id = int(tree.size());
        Program u;
        u.l = a; u.r = b; u.size = tree[a].size + tree[b].size;
        u.required = tree[a].required || tree[b].required;
        u.holes = min(255, int(tree[a].holes) + tree[b].holes);
        u.ones = min(255, int(tree[a].ones) + tree[b].ones);
        tree.push_back(u);
        ++created;
        table[p] = id;
        return id;
    }
    int parse(const string& s, int& pos) {
        char c = s[pos++];
        if (c != '(') return c == 'K';
        int a = parse(s, pos), b = parse(s, pos);
        ++pos;
        return app(a, b);
    }
    string print(int x, bool flip) const {
        if (x < 2) return (x ^ int(flip)) ? "K" : "S";
        return "(" + print(tree[x].l, flip) + " " + print(tree[x].r, flip) + ")";
    }
    int at(int t, int pos) const {
        while (pos) {
            int a = tree[t].l;
            int rightAt = 2 * tree[a].size;
            if (pos < rightAt) { t = a; --pos; }
            else { t = tree[t].r; pos -= rightAt; }
        }
        return t;
    }
    int replace(int t, int pos, int repl) {
        if (!pos) return repl;
        int a = tree[t].l, b = tree[t].r, rightAt = 2 * tree[a].size;
        return pos < rightAt ? app(replace(a, pos - 1, repl), b) :
                               app(a, replace(b, pos - rightAt, repl));
    }
    int fillHole(int t, int value) {
        if (t == 2) return value;
        if (!tree[t].holes) return t;
        int l = tree[t].l, r = tree[t].r;
        return app(fillHole(l, value), fillHole(r, value));
    }
};

struct Value {
    int l, r, wh, nf, need;
    uint32_t shape, slot;
    Count ws, ns, mass;
    unsigned char hardWh = 0, hardNf = 0;
    unsigned char variables = 0;
    unsigned char aliasSize = 255;
    int alias = -1;
};
static constexpr int unknown = -1, visiting = -2, divergent = -3;
static int nextEpoch = 0;

// A retained hash-cons table shares proven results across related programs.
// Every unfinished stack entry is cleared on a budget cut. Only a genuine
// dependency cycle is propagated as divergence.
struct Reducer {
    const Rules& rules;
    Clock::time_point end;
    int capacity, epoch, limit, tier = 1, fuel = 0, startFuel = 0;
    uint64_t allocated = 0, pastVisits = 0;
    int atoms;
    bool folding;
    bool collecting = false;
    int witness[5]{};
    Count witnessScore[5]{};
    bool stopped = false;
    Count peak = 0;
    int nfCompletions = 0;
    vector<uint64_t> slow;
    // Cutoffs are scheduling hints, indexed by the structural hash. A higher
    // tier always retries the node. Only a dependency cycle proves divergence.
    void remember(int id, bool head) {
        if (slow.empty() || tier > 2 || id < atoms) return;
        uint32_t key = nodes[id].shape;
        auto& slot = slow[key & (slow.size()-1)];
        if ((slot >> 32) != key) slot = uint64_t(key) << 32;
        int shift = head ? 4 : 0;
        if (int((slot >> shift) & 15) < tier)
            slot = (slot & ~(uint64_t(15) << shift)) | (uint64_t(tier) << shift);
    }
    vector<Value> nodes;
    vector<int> table, nfStack, args;
    struct Frame { int id, next; };
    vector<Frame> whStack;
    struct ProbeMetric { Count copies; int nested; bool applied; };
    vector<ProbeMetric> metrics;

    Reducer(const Rules& rules_, int cap, Clock::time_point stop, int probes = 0, bool fold = false)
        : rules(rules_), end(stop), capacity(cap), atoms(2 + probes), folding(fold) {
        size_t slots = 16;
        while (slots < size_t(cap) * 1.65) slots *= 2;
        table.resize(slots);
        nodes.reserve(capacity);
        args.resize(6 + max(rules.ops[0].size(), rules.ops[1].size()));
        args[4] = 0; args[5] = 1;
        reset();
    }
    void reset() {
        if (nodes.size() > table.size() / 7) fill(table.begin(), table.end(), 0);
        else for (size_t i = atoms; i < nodes.size(); ++i) table[nodes[i].slot] = 0;
        nodes.clear();
        metrics.clear();
        for (int i = 0; i < atoms; ++i) {
            nodes.push_back({-1, -1, i, i, i < 2 ? rules.arity[i] : 1000000000,
                             uint32_t(4207 + i), 0, 0, 0, 1});
            if (i < 2) { nodes.back().alias = i; nodes.back().aliasSize = 1; }
            if (i >= 2) nodes.back().variables = 1 << (i - 2);
            if (atoms > 2) metrics.push_back({Count(i == 2), 0, false});
        }
        epoch = ++nextEpoch;
    }
    void start(int work, int stage = 0) {
        pastVisits += startFuel - fuel;
        if (int(nodes.size()) + work + 64 > capacity) reset();
        limit = min(capacity, int(nodes.size()) + work);
        tier = stage + 1;
        startFuel = fuel = work * 19 + 512;
        peak = 0; nfCompletions = 0;
        fill(witness, witness+5, -1);
        fill(witnessScore,witnessScore+5,Count(12));
    }
    uint64_t effort() const {
        return 3*allocated + (pastVisits + startFuel - fuel)/4;
    }
    static void shareAlias(Value& a, Value& b) {
        if (a.aliasSize < b.aliasSize) { b.alias = a.alias; b.aliasSize = a.aliasSize; }
        else if (b.aliasSize < a.aliasSize) { a.alias = b.alias; a.aliasSize = b.aliasSize; }
    }
    void note(int id, Count cost) {
        Value& u = nodes[id];
        if (u.alias >= 0 || cost <= 12 || id < atoms) return;
        int l = u.l, r = u.r;
        Count size = min(Count(nodes[l].aliasSize),nodes[l].mass)
                   + min(Count(nodes[r].aliasSize),nodes[r].mass);
        if (size > 24) return;
        int b = size <= 8 ? 0 : size <= 12 ? 1 : size <= 16 ? 2 : size <= 20 ? 3 : 4;
        if (cost > witnessScore[b]) { witness[b] = id; witnessScore[b] = cost; }
    }
    int app(int a, int b) {
        if (folding) {
            a = simplified(a); b = simplified(b);
        }
        unsigned p = internHash(a, b) & (table.size() - 1);
        while (int id = table[p]) {
            if (nodes[id].l == a && nodes[id].r == b) return id;
            p = (p + 1) & (table.size() - 1);
        }
        int id = int(nodes.size());
        if (id >= limit) return -1;
        if ((id & 4095) == 0 && Clock::now() >= end) { stopped = true; return -1; }
        const auto& l = nodes[a];
        const auto& r = nodes[b];
        int need = max(0, l.need - 1);
        bool normal = need > 0 && l.nf == a && r.nf == b;
        Value u{a, b, need ? id : unknown, normal ? id : unknown, need,
                hashPair(l.shape, r.shape), p, 0, 0, plusCount(l.mass, r.mass)};
        u.variables = l.variables | r.variables;
        if (!slow.empty() && !normal) {
            uint64_t hint = slow[u.shape & (slow.size()-1)];
            if ((hint >> 32) == u.shape) {
                u.hardWh = (hint >> 4) & 15;
                u.hardNf = hint & 15;
            }
        }
        nodes.push_back(u); table[p] = id; ++allocated;
        if (atoms > 2) {
            metrics.push_back({plusCount(metrics[a].copies, metrics[b].copies),
                               max(metrics[a].nested, metrics[b].nested + int(a == 2)),
                               a == 2 || metrics[a].applied || metrics[b].applied});
        }
        return id;
    }
    int simplified(int id) const {
        int nf = nodes[id].nf, w = nodes[id].wh;
        return nf >= 0 ? nf : w >= 0 ? w : id;
    }
    int foldTree(Syntax& s, int t, bool outer = true) {
        if (t < 2) return t;
        auto& p = s.tree[t];
        if (p.foldedEpoch == epoch) return simplified(p.foldedNode);
        int l = foldTree(s, p.l, false);
        if (l < 0) return -1;
        int r = foldTree(s, p.r, false);
        if (r < 0) return -1;
        int x = app(l, r);
        if (x < 0) return -1;
        p.foldedEpoch = epoch; p.foldedNode = x;
        if (!outer && nodes[x].nf == unknown) {
            int oldLimit = limit, oldTier = tier, oldFuel = fuel;
            limit = min(limit, int(nodes.size()) + 32);
            tier = 1; fuel = 410;
            normal(x);
            limit = oldLimit; tier = oldTier; fuel = oldFuel;
        }
        return simplified(x);
    }
    int load(Syntax& s, int t) {
        if (t < 3) return t;
        auto& e = s.tree[t];
        if (e.epoch == epoch) return e.cache;
        int a = load(s, e.l), b = load(s, e.r);
        if (a < 0 || b < 0) return -1;
        int u = app(a, b);
        if (u >= 0) {
            e.cache = u; e.epoch = epoch;
            if (e.size < nodes[u].aliasSize) { nodes[u].alias = t; nodes[u].aliasSize = e.size; }
            if (!folding && atoms == 2) {
                if (e.noHead) nodes[u].wh = divergent;
                if (e.noNormal) nodes[u].nf = divergent;
            }
        }
        return u;
    }
    int fire(int w, int last) {
        // The head of a redex has at most three previously supplied arguments.
        if (w<2) args[0]=last;
        else {
            int x=nodes[w].l, a=nodes[w].r;
            if (x<2) { w=x; args[0]=a; args[1]=last; }
            else {
                int y=nodes[x].l, b=nodes[x].r;
                if (y<2) { w=y; args[0]=b; args[1]=a; args[2]=last; }
                else { w=nodes[y].l; args[0]=nodes[y].r; args[1]=b; args[2]=a; args[3]=last; }
            }
        }
        const auto& ops=rules.ops[w];
        if (ops.empty()) return args[rules.result[w]];
        if (ops.size()==1) return app(args[ops[0].first],args[ops[0].second]);
        int dest = 6;
        for (auto op : ops) {
            int u = app(args[op.first], args[op.second]);
            if (u < 0) return -1;
            args[dest++] = u;
        }
        return args[rules.result[w]];
    }
    // Return 0 for completion, 1 for a proof of divergence, 2 for a cutoff.
    int weak(int root) {
        if (nodes[root].wh >= 0) return 0;
        if (nodes[root].wh == divergent) return 1;
        if (nodes[root].hardWh >= tier) return 2;
        whStack.clear();
        whStack.push_back({root, -1});
        nodes[root].wh = visiting;
        int fail = 0;
        while (!whStack.empty()) {
            Frame f = whStack.back();
            Value& u = nodes[f.id];
            int dep = f.next < 0 ? u.l : f.next;
            int w = nodes[dep].wh;
            if (--fuel <= 0) { fail = 2; break; }
            if (!(fuel & 65535) && Clock::now() >= end) { stopped = true; fail = 2; break; }
            if (w < 0) {
                if (w != unknown) { fail = 1; break; }
                if (nodes[dep].hardWh >= tier) { fail = 2; break; }
                nodes[dep].wh = visiting;
                whStack.push_back({dep, -1});
                continue;
            }
            if (f.next >= 0) {
                u.wh = w;
                u.ws = plusCount(u.ws, nodes[dep].ws);
            } else if (nodes[w].need > 1) {
                int v = app(w, u.r);
                if (v < 0) { fail = 2; break; }
                u.wh = v; u.ws = nodes[dep].ws;
            } else {
                int v = fire(w, u.r);
                if (v < 0) { fail = 2; break; }
                u.ws = plusCount(nodes[dep].ws, 1);
                peak = max(peak, u.ws);
                whStack.back().next = v;
                continue;
            }
            peak = max(peak, u.ws);
            if (collecting && f.id != root) note(f.id,u.ws);
            if (!folding) shareAlias(u,nodes[u.wh]);
            whStack.pop_back();
        }
        if (fail) {
            size_t i = 0;
            for (auto f : whStack) {
                nodes[f.id].wh = fail == 1 ? divergent : unknown;
                if (fail == 2 && i++ <= whStack.size() / 2) {
                    nodes[f.id].hardWh = tier;
                    if (i <= 12) remember(f.id,true);
                }
            }
        }
        return fail;
    }
    int normal(int root) {
        if (nodes[root].nf >= 0) return 0;
        if (nodes[root].nf == divergent) return 1;
        if (nodes[root].hardNf >= tier) return 2;
        nfStack.clear();
        nfStack.push_back(root);
        nodes[root].nf = visiting;
        int fail = 0;
        while (!nfStack.empty()) {
            int id = nfStack.back();
            Value& u = nodes[id];
            if (--fuel <= 0) { fail = 2; break; }
            if (!(fuel & 65535) && Clock::now() >= end) { stopped = true; fail = 2; break; }
            if (u.wh < 0 && (fail = weak(id))) break;
            peak = max(peak, u.ws);
            int dep = u.wh;
            if (dep == id) {
                if (nodes[u.l].nf < 0) dep = u.l;
                else if (nodes[u.r].nf < 0) dep = u.r;
                else {
                    int v = app(nodes[u.l].nf, nodes[u.r].nf);
                    if (v < 0) { fail = 2; break; }
                    u.nf = v; u.ns = plusCount(nodes[u.l].ns, nodes[u.r].ns);
                }
            } else if (nodes[dep].nf >= 0) {
                u.nf = nodes[dep].nf;
                u.ns = plusCount(u.ws, nodes[dep].ns);
            }
            if (u.nf >= 0) {
                peak = max(peak, u.ns);
                if (collecting && id != root) note(id,u.ns);
                if (!folding) shareAlias(u,nodes[u.nf]);
                ++nfCompletions;
                nfStack.pop_back();
            } else {
                if (nodes[dep].nf != unknown) { fail = 1; break; }
                if (nodes[dep].hardNf >= tier) { fail = 2; break; }
                nodes[dep].nf = visiting;
                nfStack.push_back(dep);
            }
        }
        if (fail) {
            size_t i = 0;
            for (int x : nfStack) {
                nodes[x].nf = fail == 1 ? divergent : unknown;
                if (fail == 2 && i++ <= nfStack.size() / 2) {
                    nodes[x].hardNf = tier;
                    if (i <= 12) remember(x,false);
                }
            }
        }
        return fail;
    }
    int recover(Syntax& s, int id, int budget) const {
        const auto& u = nodes[id];
        if (id < 2) return budget > 0 ? id : -1;
        if (u.aliasSize <= budget && (u.aliasSize <= u.mass || u.mass > Count(budget)))
            return u.alias;
        if (budget <= 1) return -1;
        int l = recover(s,u.l,budget-1);
        if (l < 0) return -1;
        int r = recover(s,u.r,budget-s.tree[l].size);
        return r < 0 ? -1 : s.app(l,r);
    }
};

struct Entry { int id; double score; uint32_t shape; };
struct Beam {
    vector<Entry> rows;
    bool offer(Entry e, int width) {
        if (int(rows.size()) == width && e.score <= rows.back().score) return false;
        for (auto& x : rows)
            if (x.shape == e.shape && x.score == e.score) return false;
        auto pos = lower_bound(rows.begin(), rows.end(), e.score,
                               [](const Entry& x, double y) { return x.score > y; });
        rows.insert(pos, e);
        if (int(rows.size()) > width) rows.pop_back();
        return true;
    }
    int sample(Random& r) const {
        int p = r.pick(int(rows.size()));
        if (r.pick(3)) p = min(p, r.pick(int(rows.size())));
        return rows[p].id;
    }
};
struct Cell { Beam steps, volume, applied, boundary; };
struct Pending { int id; double priority; };

struct Search {
    int n, maxLeaves, vmax, req, likely, best, bestSize = 100;
    bool broadRules, expensiveRecord=false;
    uint64_t lastGainWork=0;
    bool beganAnchors=false;
    int targetLeaves=0;
    vector<pair<int,int>> deferred;
    Count record = 0;
    bool solved = false;
    Syntax& s;
    Random rng;
    Clock::time_point begin, end;
    Reducer light, heavy, eager, symbolic;
    Cell cells[2][25];
    Beam niches[2][25][5];
    Random localRng;
    vector<int> small[9];
    vector<Pending> todo[4];
    int pendingSeen[4]{};
    double spent[4]{};
    int recordTier = 0;
    struct Gadget { int id; uint32_t shape; double strength; };
    vector<Gadget> gadgets;
    Beam openDepth[25], openCopies[25], duplicators;
    Beam finishers;
    bool reqIdentity = false;
    struct Alias { uint32_t key = 0; int cheap = -1, slow = -1; double density = 0; };
    vector<Alias> aliases = vector<Alias>(1 << 16);
    vector<int> harvested;
    uint64_t trials = 0;

    Search(int n_, int v, Syntax& syn, const Rules& rule, Clock::time_point start,
           Clock::time_point stop)
        : n(n_), maxLeaves(n_), vmax(v), req(syn.requirement), s(syn), begin(start), end(stop),
          light(rule, min(120000, v), stop), heavy(rule, min(v, 1100000), stop),
          eager(rule, min(85000, v), stop, 0, true), symbolic(rule, 32000, stop, 4) {
        int high=max(rule.ops[0].size(),rule.ops[1].size());
        int low=min(rule.ops[0].size(),rule.ops[1].size());
        int freeLeaves=n-(req<0 ? 0 : s.tree[req].size-1);
        // A branching rewrite allocates more applications per head reduction.
        // Give the first simulation more space on these rules and on long trees.
        broadRules=high>=4 || (2*high+low)*freeLeaves>128;

        if (broadRules) light.slow.resize(1<<17);
        likely = rule.copies[1] > rule.copies[0] ? 1 : 0;
        best = req < 0 ? likely : req;
        rng.x ^= uint64_t(n) * 0xe7037ed1a0b428dbULL;
        localRng.x ^= uint64_t(n + 17*rule.arity[0] + 113*rule.arity[1]) * 0x9e3779b185ebca87ULL;
    }
    bool live() const { return !light.stopped && !heavy.stopped && !eager.stopped && Clock::now() < end; }
    // Fixed search work drives scheduling. The real clock only decides when
    // to return the best verified expression found along this trajectory.
    uint64_t effort() const {
        return 5*s.created + 8*trials + light.effort() + heavy.effort()
             + eager.effort() + symbolic.effort();
    }
    int rune() { return rng.pick(100) < 78 ? likely : (likely ^ 1); }
    void queue(int level, int id, double rank) {
        auto& q = todo[level];
        ++pendingSeen[level];
        Pending p{id, rank};
        if (q.size() < 1600) { q.push_back(p); return; }
        int a = rng.pick(int(q.size())), b = rng.pick(int(q.size()));
        if (q[b].priority < q[a].priority) a = b;
        if (rank >= q[a].priority || rng.pick(14) == 0) q[a] = p;
    }
    void evaluate(int id, int stage = 0) {
        if (id < 0) return;
        Program& prog = s.tree[id];
        if (prog.size > n || prog.level >= stage || prog.holes) return;
        ++trials;
        prog.level = stage;
        static constexpr int budgets[] = {3400, 12000, 48000, 190000, 1000000};
        Reducer& e = stage >= 3 ? heavy : light;
        static constexpr int smaller[] = {1100,4900,22000,110000,1000000};
        e.start(min(vmax,broadRules ? budgets[stage] : smaller[stage]),stage);
        e.collecting = stage > 0 || trials % 8 == 0;
        int root = e.load(s, id);
        int status = root < 0 ? 2 : e.normal(root);
        if (e.collecting && harvested.size() < 2000) {
            for (int v : e.witness) if (v >= 0) {
                int x = e.recover(s,v,n);
                if (x >= 0 && s.tree[x].level < 0) harvested.push_back(x);
            }
        }
        if (status) {
            if (status == 1 && root >= 0) {
                prog.noHead = e.nodes[root].wh == divergent;
                prog.noNormal = true;
            }
            if (root >= 0 && stage < 3 && prog.size >= 4) {
                const auto& raw = e.nodes[root];
                double partial = min(160., logCount(e.peak));
                uint32_t sig = raw.wh >= 0 ? e.nodes[raw.wh].shape : raw.shape;
                if (raw.wh >= 0) partial += 3 + min(30., logCount(raw.ws));
                cells[prog.required][prog.size].boundary.offer({id, partial, sig}, 15);
            }
            if (status == 2 && stage < 4) {
                if (!prog.certified && stage <= 1) {
                    eager.start(stage == 0 ? 220 : 1300, stage + 1);
                    int er = eager.foldTree(s, id);
                    prog.certified = er >= 0 && eager.normal(er) == 0;
                }
                if (stage == 0 && prog.certified) {
                    evaluate(id, 1);
                    return;
                }
                double hint = logCount(e.peak);
                hint += 2.0 * log2(1. + min(1000, e.nfCompletions));
                if (req >= 0 && prog.required) hint += 3;
                if (prog.certified) hint = 100000. + min(10000., hint);
                queue(stage, id, hint);
            } else prog.level = 8;
            return;
        }
        accept(id,stage,e,root);
    }
    void accept(int id, int stage, Reducer& e, int root) {
        auto& prog=s.tree[id];
        prog.level = 8;
        auto& u = e.nodes[root];
        auto& nf = e.nodes[u.nf];
        bool ok = req < 0 || prog.required;
        if (ok && (!solved || u.ns > record || (u.ns == record && prog.size < bestSize))) {
            best = id; record = u.ns; bestSize = prog.size; solved = true;
            recordTier = stage;
            expensiveRecord |= stage>=2;
            lastGainWork=effort()+160*trials;
        }
        auto& cell = cells[prog.required][prog.size];
        double sc = logCount(u.ns);
        prog.score = float(sc);
        prog.normalKey = nf.shape;
        auto& alias = aliases[nf.shape & (aliases.size()-1)];
        double density = sc / sqrt(double(prog.size));
        if (alias.cheap < 0 || alias.key != nf.shape) alias = {nf.shape,id,id,density};
        else {
            if (prog.size < s.tree[alias.cheap].size) alias.cheap = id;
            if (density > alias.density) { alias.slow = id; alias.density = density; }
        }
        cell.steps.offer({id, sc, nf.shape}, 22);
        int minority = likely ? prog.size - prog.ones : prog.ones;
        niches[prog.required][prog.size][min(4,minority)].offer({id,sc,nf.shape},8);
        double volume = logCount(nf.mass);
        prog.volume = float(volume);
        cell.volume.offer({id, volume + 0.14 * sc + 0.02 * logCount(u.ws), nf.shape}, 16);
        // Reward a function that became expensive only when supplied with a
        // continuation. Some excellent functions even diverge in isolation.
        if (sc > 3) {
            int prefix = id;
            for (int j = 0; j < 4 && prefix >= 2; ++j) {
                prefix = s.tree[prefix].l;
                const auto& sub = s.tree[prefix];
                int extra = prog.size - sub.size;
                if (extra > 6 || sub.size < 2) break;
                double credit = sc / (1.0 + .14 * extra);
                uint32_t signature = hashPair(uint32_t(prefix), nf.shape);
                cells[sub.required][sub.size].applied.offer({prefix, credit, signature}, 14);
            }
        }
    }
    bool promote() {
        static const double share[] = {.135, .065, .042, .035};
        double work = double(effort()), due = 0;
        bool deep = (record >> 40) > 220 || (trials > 10000 && pendingSeen[0]*12ULL < trials);
        int level = -1;
        for (int i = 0; i < 4; ++i) {
            double fraction = share[i] * (deep && i >= 2 ? 2.7 : 1.);
            double d = work - spent[i] / fraction;
            if (d > due && !todo[i].empty()) { due = d; level = i; }
        }
        if (level < 0) return false;
        auto& q = todo[level];
        int idx = rng.pick(int(q.size()));
        int choices = rng.pick(5) ? 9 : 1;
        for (int j = 1; j < choices; ++j) {
            int i = rng.pick(int(q.size()));
            if (q[i].priority > q[idx].priority) idx = i;
        }
        int id = q[idx].id;
        q[idx] = q.back(); q.pop_back();
        uint64_t start = effort();
        int activeSize = n;
        if (!broadRules && s.tree[id].size>n) deferred.push_back({id,level+1});
        else {
            if (broadRules || req>=0) n=maxLeaves;
            evaluate(id,level+1);
            n=activeSize;
        }
        spent[level] += double(max<uint64_t>(25,effort()-start));
        return true;
    }
    void compact() {
        vector<int> map(s.tree.size());
        auto roots = [&](auto use) {
            use(best);
            if (req >= 0) use(req);
            for (auto& group : cells) for (auto& c : group)
                for (Beam* b : {&c.steps, &c.volume, &c.applied, &c.boundary}) for (auto& row : b->rows) use(row.id);
            for (auto& q : todo) for (auto& row : q) use(row.id);
            for (auto& g : gadgets) use(g.id);
            for (auto* list : {openDepth, openCopies}) for (int i = 1; i <= maxLeaves; ++i)
                for (auto& row : list[i].rows) use(row.id);
            for (auto& bank : small) for (int& id : bank) use(id);
            for (auto& row:deferred) use(row.first);
            for (auto& row : duplicators.rows) use(row.id);
            for (auto& row : finishers.rows) use(row.id);
            for (int& row : harvested) use(row);
            for (auto& group : niches) for (auto& size : group)
                for (auto& bin : size) for (auto& row : bin.rows) use(row.id);
        };
        roots([&](int& id) { map[id] = 1; });
        for (int i = int(map.size()) - 1; i >= 3; --i)
            if (map[i]) { map[s.tree[i].l] = 1; map[s.tree[i].r] = 1; }
        map[0] = 0; map[1] = 1; map[2] = 2;
        int dest = 3;
        fill(s.table.begin(), s.table.end(), 0);
        for (int i = 3; i < int(map.size()); ++i) if (map[i]) {
            auto v = s.tree[i];
            v.l = map[v.l]; v.r = map[v.r];
            unsigned slot = internHash(v.l, v.r) & (s.table.size() - 1);
            while (s.table[slot]) slot = (slot + 1) & (s.table.size() - 1);
            s.tree[dest] = v; s.table[slot] = dest; map[i] = dest++;
        }
        roots([&](int& id) { id = map[id]; });
        s.requirement = req;
        s.tree.resize(dest);
        fill(aliases.begin(),aliases.end(),Alias{});
        light.reset(); heavy.reset(); symbolic.reset();
    }
    int randomTree(int sz, int bias) {
        if (sz == 1) return rng.pick(100) < bias ? likely : 1 - likely;
        int a = 1 + rng.pick(sz - 1);
        if (rng.pick(4) == 0) a = sz - 1;
        int left = randomTree(a, bias), right = randomTree(sz - a, bias);
        return s.app(left, right);
    }
    int piece(int sz, bool withReq = false) {
        auto& c = cells[withReq][sz];
        if (!c.applied.rows.empty() && rng.pick(6) == 0) return c.applied.sample(rng);
        if (!c.steps.rows.empty() && rng.pick(100) < (withReq ? 100 : 58))
            return rng.pick(3) ? c.steps.sample(rng) : c.volume.sample(rng);
        if (withReq && req >= 0 && s.tree[req].size <= sz) {
            int rem = sz - s.tree[req].size;
            if (!rem) return req;
            int donor = randomTree(rem, 55 + rng.pick(46));
            return rng.pick(2) ? s.app(req, donor) : s.app(donor, req);
        }
        int biases[] = {100, 97, 85, 70, 48, 20};
        return randomTree(sz, biases[rng.pick(6)]);
    }
    int position(int size) { return rng.pick(7) ? rng.pick(2 * size - 1) : 0; }
    int includeReq(int t) {
        if (t < 0 || req < 0 || s.tree[t].required) return t;
        int sz = s.tree[t].size, rs = s.tree[req].size;
        if (reqIdentity && sz + rs <= n && rng.pick(2)) {
            int p = position(sz);
            return s.replace(t, p, s.app(req, s.at(t, p)));
        }
        if (rng.pick(2)) {
            for (int h = 0; h < 2; ++h) {
                int argc = light.rules.arity[h], arg = light.rules.result[h];
                if (arg >= 4 || argc < 2 || sz + rs + argc - 1 > n) continue;
                int p = position(sz), wrapped = h;
                for (int j = 0; j < argc; ++j)
                    wrapped = s.app(wrapped, j == arg ? s.at(t,p) :
                                     j == (arg + 1) % argc ? req : likely);
                return s.replace(t, p, wrapped);
            }
        }
        for (int i = 0; i < 5; ++i) {
            int p = rng.pick(2 * sz - 1), a = s.at(t, p);
            if (sz - s.tree[a].size + rs <= n) return s.replace(t, p, req);
        }
        return -1;
    }
    int mutate(int t) {
        int sz = s.tree[t].size;
        int p = position(sz), a = s.at(t, p);
        int as = s.tree[a].size, room = n - sz + as;
        if (sz > 2 && rng.pick(5) == 0) {
            int at = p;
            if (a < 2) { at = 0; a = t; }
            int l = s.tree[a].l, r = s.tree[a].r;
            if (rng.pick(2)) swap(l, r);
            int rest = s.replace(t, at, l);
            if (rest < 0) return t;
            int q = position(s.tree[rest].size), x = s.at(rest, q);
            return s.replace(rest, q, rng.pick(2) ? s.app(r, x) : s.app(x, r));
        }
        int op = rng.pick(100), v = a;
        if (op < 28 && sz < n) {
            int k = 1 + rng.pick(min(n - sz, rng.pick(4) ? 4 : 9));
            int g = piece(k);
            v = rng.pick(2) ? s.app(a, g) : s.app(g, a);
        } else if (op < 43 && a >= 2) {
            int l = s.tree[a].l, r = s.tree[a].r;
            switch (rng.pick(5)) {
            case 0: v = s.app(r, l); break;
            case 1: v = l; break;
            case 2: v = r; break;
            case 3: if (l >= 2) v = s.app(s.tree[l].l, s.app(s.tree[l].r, r)); break;
            default: if (r >= 2) v = s.app(s.app(l, s.tree[r].l), s.tree[r].r); break;
            }
        } else if (op < 57 && a >= 2) {
            int q = 1 + rng.pick(2 * as - 2);
            int child = s.at(a, q);
            int growth = as - s.tree[child].size;
            if (growth <= n - sz) v = s.replace(a, q, a);
            else v = child;
        } else if (op < 68) {
            int j = rng.pick(2 * sz - 1), b = s.at(t, j);
            if (s.tree[b].size <= room) v = b;
            if (s.tree[b].size <= n - sz && rng.pick(2)) v = s.app(a, b);
        } else if (op < 77 && a < 2) {
            v = a ^ 1;
        } else {
            int k = rng.pick(4) ? max(1, min(room, as + rng.pick(7) - 3))
                                : 1 + rng.pick(room);
            v = piece(k);
        }
        if (v == a) return t;
        return s.replace(t, p, v);
    }
    int parent() {
        bool need = req >= 0 && rng.pick(100) < 73;
        int lo = need ? s.tree[req].size : 1;
        int size = lo + rng.pick(n - lo + 1);
        if (rng.pick(4) == 0) size = max(size, lo + rng.pick(n - lo + 1));
        if (rng.pick(12) == 0 && solved && bestSize <= n) return best;
        if (rng.pick(3) == 0) {
            int candidates[25], count = 0;
            double previous = 1.;
            for (int i = lo; i <= n; ++i) {
                auto& rows = cells[need][i].steps.rows;
                if (!rows.empty() && rows.front().score > previous * 1.015) {
                    candidates[count++] = i;
                    previous = rows.front().score;
                }
            }
            if (count) {
                int i = max(rng.pick(count),rng.pick(count));
                return cells[need][candidates[i]].steps.sample(rng);
            }
        }
        return piece(size, need);
    }
    void generate() {
        int op = rng.pick(100), t;
        if (op < 59) {
            t = parent();
            if (t < 0) return;
            t = mutate(t);
            if (t >= 0 && rng.pick(6) == 0) t = mutate(t);
        } else if (op < 77) {
            int sz = 2 + rng.pick(n - 1);
            int a = 1 + rng.pick(sz - 1), b = sz - a;
            bool need = req >= 0 && rng.pick(4);
            bool lr = need && a >= s.tree[req].size && (b < s.tree[req].size || rng.pick(2));
            int l = piece(a, lr), r = piece(b, need && !lr && b >= s.tree[req].size);
            t = s.app(l, r);
        } else if (op < 91) {
            t = parent();
            if (t < 0) return;
            int sz = s.tree[t].size;
            int p = position(sz), a = s.at(t, p);
            int count = 1 + rng.pick(3);
            int g = piece(1 + rng.pick(3));
            if (g < 0) return;
            while (count-- && sz + s.tree[g].size <= n && a >= 0) {
                a = rng.pick(4) ? s.app(a, g) : s.app(g, a);
                sz += s.tree[g].size;
            }
            t = s.replace(t, p, a);
        } else {
            int size = 3 + rng.pick(n - 2);
            t = randomTree(size, rng.pick(101));
        }
        if (t >= 0 && req >= 0 && !s.tree[t].required && rng.pick(4))
            t = includeReq(t);
        evaluate(t);
    }
    void expand(int t) {
        int sz = s.tree[t].size;
        for (int p = 0; p < 2 * sz - 1; ++p) {
            int a = s.at(t, p);
            for (int g : {likely, 1 - likely}) {
                evaluate(s.replace(t, p, s.app(a, g)));
                evaluate(s.replace(t, p, s.app(g, a)));
            }
            if (sz + 2 <= n) {
                int g = s.app(likely, likely);
                evaluate(s.replace(t, p, s.app(a, g)));
                evaluate(s.replace(t, p, s.app(g, a)));
            }
        }
    }
    void repeatContext() {
        int size = 1 + rng.pick(n - 2);
        bool need = req >= 0 && size >= s.tree[req].size && rng.pick(2);
        int t = piece(size, need);
        if (t < 0) return;
        int p = position(size), a = s.at(t, p);
        int lim = min(5, n - size), g = piece(1 + rng.pick(lim));
        if (g < 0) return;
        bool left = rng.pick(2);
        while (size + s.tree[g].size <= n) {
            a = left ? s.app(g, a) : s.app(a, g);
            int cand = s.replace(t, p, a);
            if (cand < 0) return;
            size += s.tree[g].size;
            evaluate(cand);
            if (size < n) {
                evaluate(s.app(cand, likely));
                evaluate(s.app(cand, likely ^ 1));
            }
        }
    }
    void testTails(int t) {
        if (t < 0) return;
        evaluate(t);
        int sz = s.tree[t].size;
        for (int last : {likely, likely ^ 1, req}) if (last >= 0) {
            int budget = n - sz - s.tree[last].size;
            if (budget < 0) continue;
            int x = s.app(t, last);
            evaluate(x);
            if (budget >= 1) {
                evaluate(s.app(x, likely));
                evaluate(s.app(s.app(t, likely), last));
                evaluate(s.app(t, s.app(likely, last)));
            }
        }
    }
    void homogeneous(int depth) {
        vector<vector<int>> bank(13);
        bank[1] = {likely};
        for (int k = 2; k <= min(n, depth); ++k) {
            for (int j = 1; j < k; ++j)
                for (int l : bank[j]) for (int r : bank[k-j]) {
                    int t = s.app(l, r);
                    bank[k].push_back(t);
                    testTails(t);
                    if ((bank[k].size() & 31) == 0 && !live()) return;
                }
        }
    }
    void findGadgets() {
        // Observe small functions on neutral arguments. Their output trees
        // identify distinct behaviours without assuming identities for S or K.
        for (int size = 1; size <= 5; ++size) {
            for (int t : small[size]) {
                symbolic.start(240);
                int w = symbolic.load(s, t);
                uint32_t signature = 4891;
                double strength = 0;
                for (int k = 0; k < 4 && w >= 0; ++k) {
                    w = symbolic.app(w, k + 2);
                    if (w < 0 || symbolic.normal(w)) break;
                    const auto& x = symbolic.nodes[symbolic.nodes[w].nf];
                    const auto& metric = symbolic.metrics[symbolic.nodes[w].nf];
                    if (k == 0 && !metric.applied && metric.copies > 1)
                        duplicators.offer({t, logCount(metric.copies) / size, x.shape}, 12);
                    if (x.variables != (1 << (k+1)) - 1 || symbolic.nodes[w].nf == k+2)
                        finishers.offer({t, 1. / (size + .15*k) + .005 * logCount(symbolic.nodes[w].ns), x.shape}, 16);
                    signature = hashPair(signature, x.shape);
                    if (x.variables) strength = max(strength, (logCount(x.mass) +
                        .16 * logCount(symbolic.nodes[w].ns)) / (1.0 + .35 * k));
                }
                auto it = find_if(gadgets.begin(), gadgets.end(), [&](const Gadget& g) {
                    return g.shape == signature;
                });
                if (it == gadgets.end()) gadgets.push_back({t, signature, strength / sqrt(double(size))});
            }
        }
        stable_sort(gadgets.begin(), gadgets.end(), [](const Gadget& a, const Gadget& b) {
            return a.strength > b.strength;
        });
        if (req >= 0) {
            symbolic.start(3000);
            int x = symbolic.load(s, req);
            if (x >= 0) x = symbolic.app(x, 2);
            if (x >= 0 && symbolic.normal(x) == 0) reqIdentity = symbolic.nodes[x].nf == 2;
        }
    }
    int gadget() {
        int k = int(gadgets.size());
        if (!k || rng.pick(3) == 0) return rune();
        int p = rng.pick(k);
        if (rng.pick(3)) p = min(p, rng.pick(min(25, k)));
        return gadgets[p].id;
    }
    void ground(int t, int replacement) {
        if (replacement < 0) return;
        int size = s.tree[t].size + s.tree[t].holes * (s.tree[replacement].size - 1);
        if (size > n) return;
        int x = s.fillHole(t, replacement);
        if (x < 0) return;
        evaluate(x);
        if (size < n) {
            evaluate(s.app(x, likely)); evaluate(s.app(x, likely ^ 1));
        }
    }
    void assessOpen(int t) {
        if (t < 0 || s.tree[t].probed || !s.tree[t].holes || s.tree[t].size > n) return;
        s.tree[t].probed = true;
        int sz = s.tree[t].size;
        symbolic.start(640);
        int u = symbolic.load(s, t);
        if (u < 0 || symbolic.normal(u)) return;
        int nf = symbolic.nodes[u].nf;
        const auto& m = symbolic.metrics[nf];
        if (!m.copies) return;
        uint32_t shape = symbolic.nodes[nf].shape;
        double copies = logCount(m.copies), steps = logCount(symbolic.nodes[u].ns);
        bool keep = openDepth[sz].offer({t, double(m.nested) + .045 * copies + .009 * steps, shape}, 18);
        keep |= openCopies[sz].offer({t, copies + .08 * steps, shape}, 16);
        if (!keep) return;
        ground(t, likely); ground(t, likely ^ 1);
        if (req >= 0) ground(t, req);
        ground(t, s.app(likely, likely));
        if (!duplicators.rows.empty()) {
            ground(t, duplicators.rows.front().id);
            ground(t, duplicators.sample(rng));
        }
        ground(t, gadget());
        int room = 1 + (n - sz) / s.tree[t].holes;
        if (room > 1) ground(t, piece(room));
    }
    int openProgram(int size) {
        Beam& b = rng.pick(2) ? openDepth[size] : openCopies[size];
        if (!b.rows.empty() && rng.pick(5)) return b.sample(rng);
        int base = piece(size);
        if (base < 0) return 2;
        int p = rng.pick(2 * size - 1);
        while (s.at(base, p) >= 3) ++p;
        return s.replace(base, p, 2);
    }
    void composeOpen() {
        int size = 1 + rng.pick(n - 1);
        int t = openProgram(size);
        if (t < 0) return;
        size = s.tree[t].size;
        int room = n - size;
        if (!room) return;
        int op = rng.pick(6);
        if (op == 0 || op == 1) {
            int k = 1 + room / s.tree[t].holes;
            int g = openProgram(1 + rng.pick(k));
            if (g >= 0) assessOpen(s.fillHole(t, g));
        } else if (op == 2) {
            int closed = parent();
            if (closed < 0) return;
            int sz = s.tree[closed].size;
            int p = position(sz);
            if (sz + size - s.tree[s.at(closed, p)].size <= n)
                assessOpen(s.replace(closed, p, t));
        } else {
            int p = position(size), a = s.at(t, p);
            int k = 1 + rng.pick(min(room, 6));
            int g = req >= 0 && !s.tree[t].required && s.tree[req].size <= room && !rng.pick(4)
                    ? req : piece(k);
            if (g < 0) return;
            bool left = rng.pick(2);
            while (size + s.tree[g].size <= n) {
                a = left ? s.app(g, a) : s.app(a, g);
                if (a < 0) return;
                assessOpen(s.replace(t, p, a));
                size += s.tree[g].size;
                if (rng.pick(3) == 0) break;
            }
        }
    }
    void macros() {
        int a = gadget(), b = rng.pick(2) ? gadget() : likely;
        int c = req >= 0 && rng.pick(2) ? req : rng.pick(2) ? (likely ^ 1) : gadget();
        int t = rng.pick(2) ? a : c;
        int dir = rng.pick(4), op = rng.pick(6);
        for (int i = 0; i < 15; ++i) {
            if (t < 0) return;
            int g = (op == 0 || (op == 1 && (i&1)) || (op == 2 && i % 3 == 0)) ? b : a;
            if (op == 3) g = b;
            if (op == 4) g = (i & 2) ? b : a;
            if (op == 5) g = rng.pick(3) ? a : b;
            int sz = s.tree[t].size;
            if (sz + s.tree[g].size > n) return;
            bool left = dir == 1 || (dir == 2 && (i & 1)) || (dir == 3 && !rng.pick(3));
            t = left ? s.app(g,t) : s.app(t,g);
            if (t < 0) return;
            testTails(t);
            if (s.tree[t].size + s.tree[c].size <= n) {
                int x = s.app(t, c);
                if (x < 0) return;
                evaluate(x);
                if (s.tree[x].size + s.tree[b].size <= n) evaluate(s.app(x,b));
                evaluate(s.app(c,t));
            }
        }
    }
    void changeLabels(int t) {
        int sz = s.tree[t].size;
        vector<int> leaves;
        int shape = t;
        for (int p = 0; p < 2 * sz - 1; ++p) {
            int a = s.at(t, p);
            if (a >= 2) continue;
            leaves.push_back(p);
            if (a != likely) {
                shape = s.replace(shape, p, likely);
                if (shape < 0) return;
            }
        }
        if (shape < 0) return;
        for (unsigned i = 0; i < leaves.size(); ++i) {
            int one = s.replace(shape, leaves[i], likely ^ 1);
            if (one < 0) return;
            evaluate(one);
            for (unsigned j = 0; j < i; ++j)
                evaluate(s.replace(one, leaves[j], likely ^ 1));
            if (req >= 0 && sz + s.tree[req].size - 1 <= n)
                evaluate(s.replace(shape, leaves[i], req));
        }
    }
    void repair() {
        bool need = req >= 0 && rng.pick(3);
        int lo = max(5, need ? s.tree[req].size : 1);
        int size = lo + rng.pick(n - lo + 1);
        auto& q = cells[need][size].boundary;
        if (q.rows.empty()) return;
        int t = q.sample(rng);
        int g = finishers.rows.empty() ? (likely^1) : finishers.sample(rng);
        if (size < n) testTails(t);
        int p = position(size);
        for (int trial = 0; trial < 4; ++trial) {
            if (trial) p = position(size);
            int a = s.at(t,p), remaining = n - size + s.tree[a].size;
            for (int d : {likely, likely^1, g, req}) {
                if (d < 0 || s.tree[d].size > remaining) continue;
                evaluate(s.replace(t,p,d));
                if (size + s.tree[d].size <= n) {
                    evaluate(s.replace(t,p,s.app(a,d)));
                    evaluate(s.replace(t,p,s.app(d,a)));
                }
            }
        }
    }
    // Match a rule backwards to compress repeated syntactic arguments. The
    // forward direction exposes copies that can subsequently mutate separately.
    bool match(int h, int pattern, int t, array<int,4>& args) {
        if (pattern < 4) {
            if (args[pattern] < 0) args[pattern] = t;
            return args[pattern] == t;
        }
        if (pattern < 6) return pattern - 4 == t;
        if (t < 3) return false;
        auto [a,b] = light.rules.ops[h][pattern-6];
        return match(h,a,s.tree[t].l,args) && match(h,b,s.tree[t].r,args);
    }
    int emit(int h, int pattern, const array<int,4>& args) {
        if (pattern < 4) return args[pattern];
        if (pattern < 6) return pattern-4;
        auto [a,b] = light.rules.ops[h][pattern-6];
        return s.app(emit(h,a,args),emit(h,b,args));
    }
    void algebra(int t) {
        int sz = s.tree[t].size;
        for (int p = 0; p < 2 * sz - 1; ++p) {
            int a = s.at(t,p);
            for (int h = 0; h < 2; ++h) {
                array<int,4> args = {-1,-1,-1,-1};
                if (!match(h,light.rules.result[h],a,args)) continue;
                int v = h;
                for (int j = 0; j < light.rules.arity[h]; ++j)
                    v = s.app(v,args[j] >= 0 ? args[j] :
                                req >= 0 && !s.tree[t].required ? req : rune());
                if (v >= 0 && sz - s.tree[a].size + s.tree[v].size <= n)
                    evaluate(s.replace(t,p,v));
            }
            array<int,4> rev{};
            int head = a, count = 0;
            while (head >= 3 && count < 4) {
                rev[count++] = s.tree[head].r;
                head = s.tree[head].l;
            }
            if (head >= 2 || count != light.rules.arity[head]) continue;
            reverse(rev.begin(), rev.begin()+count);
            int v = emit(head,light.rules.result[head],rev);
            if (v >= 0 && sz - s.tree[a].size + s.tree[v].size <= n) {
                int x = s.replace(t,p,v);
                evaluate(x);
                if (x >= 0 && rng.pick(2)) evaluate(mutate(x));
            }
        }
    }
    void crossover() {
        int a = parent(), b = parent();
        if (a < 0 || b < 0) return;
        int donor = s.at(b, position(s.tree[b].size));
        if (donor < 2 && rng.pick(2)) donor = b;
        int size = s.tree[a].size;
        for (int i = 0; i < 10; ++i) {
            int p = position(size), x = s.at(a,p);
            if (size + s.tree[donor].size - s.tree[x].size <= n)
                evaluate(s.replace(a,p,donor));
            if (size + s.tree[donor].size <= n)
                evaluate(s.replace(a,p,rng.pick(2) ? s.app(x,donor) : s.app(donor,x)));
        }
    }
    void equivalent(int t) {
        int sz = s.tree[t].size;
        for (int p = 0; p < 2*sz-1; ++p) {
            int x = s.at(t,p);
            uint32_t key = s.tree[x].normalKey;
            if (!key) continue;
            auto entry = aliases[key & (aliases.size()-1)];
            if (entry.cheap < 0 || entry.key != key) continue;
            for (int r : {entry.cheap,entry.slow}) {
                if (r == x || sz - s.tree[x].size + s.tree[r].size > n) continue;
                int u = s.replace(t,p,r);
                evaluate(u);
                if (u >= 0 && s.tree[u].size < sz && !rng.pick(3)) extrapolate(u);
            }
        }
    }
    void redexFamily() {
        int h = rune(), arity = light.rules.arity[h], size = 1;
        int fav = rng.pick(arity);
        for (int j = 0; j < arity; ++j)
            if (light.rules.occurrences[h][j] > light.rules.occurrences[h][fav]) fav = j;
        array<int,4> ar{};
        for (int j = 0; j < arity; ++j) if (j != fav) {
            int room = n - size - arity;
            int x = j && j-1 != fav && rng.pick(4) == 0 ? ar[j-1] :
                    rng.pick(3) ? piece(1+rng.pick(max(1,min(4,room)))) : gadget();
            if (x < 0 || s.tree[x].size > room) x = rune();
            ar[j] = x; size += s.tree[x].size;
        }
        if (size >= n) return;
        auto plugged = [&](int x) {
            int t = h;
            for (int j = 0; j < arity; ++j) t = s.app(t,j == fav ? x : ar[j]);
            return t;
        };
        int pattern = plugged(2);
        assessOpen(pattern);
        int x = piece(1+rng.pick(n-size));
        if (x < 0) return;
        int t = plugged(x);
        if (t >= 0) testTails(t);
        if (req >= 0 && size+s.tree[req].size <= n) testTails(plugged(req));
    }
    void polish() {
        if (!solved || bestSize < 3 || bestSize > n) return;
        int t = best;
        if (rng.pick(4) == 0) {
            auto& pool = cells[req>=0][bestSize].steps;
            if (!pool.rows.empty()) t = pool.sample(rng);
        }
        int size = s.tree[t].size, p = position(size), x = s.at(t,p);
        if (x < 3) { x = t; p = 0; }
        int l = s.tree[x].l, r = s.tree[x].r;
        if (s.tree[l].size < s.tree[r].size) swap(l,r);
        if (rng.pick(6) == 0) swap(l,r);
        int base = s.replace(t,p,l);
        if (base < 0) return;
        int room = n-s.tree[base].size;
        if (!room) return;
        int g = piece(1+rng.pick(min(7,room)));
        if (req>=0 && !s.tree[base].required && s.tree[req].size<=room) g = req;
        if (g < 0) return;
        for (int pos = 0; pos < 2*s.tree[base].size-1; ++pos) {
            int a = s.at(base,pos);
            for (int v : {s.app(a,g),s.app(g,a)}) {
                int cand = s.replace(base,pos,v);
                evaluate(cand);
                if (cand >= 0 && s.tree[cand].level < 2 && !rng.pick(7))
                    evaluate(cand,min(2,max(1,recordTier)));
            }
            if (!(pos&7) && !live()) break;
        }
    }
    int labeled(int size, int minority) {
        if (size == 1) return likely ^ int(minority != 0);
        int left = 1 + rng.pick(size-1);
        if (rng.pick(3) == 0) left = rng.pick(2) ? 1 : size-1;
        int low = max(0,minority-(size-left)), high = min(left,minority);
        int rareLeft = low + rng.pick(high-low+1);
        int a = labeled(left,rareLeft), b = labeled(size-left,minority-rareLeft);
        return s.app(a,b);
    }
    int islandParent(bool need) {
        int lo = max(5,need ? s.tree[req].size : 1);
        int size = lo + rng.pick(n-lo+1);
        if (rng.pick(2)) size = max(size,lo+rng.pick(n-lo+1));
        int bin = rng.pick(5);
        for (int j = 0; j < 5; ++j) {
            auto& pool = niches[need][size][(bin+j)%5];
            if (!pool.rows.empty()) return pool.sample(rng);
        }
        return piece(size,need);
    }
    void evolveNiche() {
        // Descendents of the same parent are evaluated consecutively so they
        // share the reducer cache. Separate populations keep rare-symbol counts
        // from collapsing to a single composition.
        swap(rng,localRng);
        bool need = req >= 0 && rng.pick(5) != 0;
        int p = islandParent(need), donor = islandParent(false);
        if (p < 0 || donor < 0) { swap(rng,localRng); return; }
        for (int j = 0; j < 20; ++j) {
            int size = s.tree[p].size;
            int at = position(size), old = s.at(p,at);
            int as = s.tree[old].size, room = n-size+as;
            int op = rng.pick(6), q = p;
            if (op == 0 || op == 1) {
                int k = max(1,min(room,as+rng.pick(5)-2));
                int rare = likely ? as-s.tree[old].ones : s.tree[old].ones;
                int g = labeled(k,max(0,min(k,rare+rng.pick(3)-1)));
                q = s.replace(p,at,g);
            } else if (op == 2) {
                int ds = s.tree[donor].size;
                int g = s.at(donor,position(ds));
                if (s.tree[g].size <= room) q = s.replace(p,at,g);
            } else if (op == 3 && size < n) {
                int k = min(n-size,1+rng.pick(5));
                int g = labeled(k,rng.pick(3) ? 0 : 1);
                q = s.replace(p,at,rng.pick(2) ? s.app(old,g) : s.app(g,old));
            } else {
                q = mutate(p);
                if (q >= 0 && rng.pick(4) == 0) q = mutate(q);
            }
            if (q < 0 || q == p) continue;
            if (need && !s.tree[q].required) q = includeReq(q);
            if (q < 0) continue;
            evaluate(q);
            if (s.tree[q].level < 1 && !rng.pick(5)) evaluate(q,1);
            if (s.tree[q].score >= 0 && (s.tree[q].score >= s.tree[p].score ||
                (s.tree[q].score >= .82*s.tree[p].score && rng.pick(4)==0))) p = q;
        }
        swap(rng,localRng);
    }
    // Relocate intact subtrees. This also admits same-size moves once the
    // entire leaf budget is in use.
    void neighborhood(int t, int mode) {
        int sz = s.tree[t].size;
        if (mode == 0 && sz < n) expand(t);
        for (int p = 0; p < 2 * sz - 1; ++p) {
            int a = s.at(t, p);
            if (a < 2) {
                if (!mode) evaluate(s.replace(t, p, a ^ 1));
                continue;
            }
            int l = s.tree[a].l, r = s.tree[a].r;
            if (!mode) {
                evaluate(s.replace(t, p, s.app(r, l)));
                if (l >= 2) evaluate(s.replace(t, p, s.app(s.tree[l].l, s.app(s.tree[l].r, r))));
                if (r >= 2) evaluate(s.replace(t, p, s.app(s.app(l, s.tree[r].l), s.tree[r].r)));
            }
            for (int side = 0; side < 2; ++side, swap(l, r)) {
                if (s.tree[r].size > (mode ? 6 : 2)) continue;
                int rest = s.replace(t, p, l);
                if (rest < 0) return;
                evaluate(rest);
                for (int q = 0; q < 2 * s.tree[rest].size - 1; ++q) {
                    int x = s.at(rest, q);
                    evaluate(s.replace(rest, q, s.app(r, x)));
                    evaluate(s.replace(rest, q, s.app(x, r)));
                }
            }
            if ((p & 3) == 0 && !live()) return;
        }
    }
    void extrapolate(int t) {
        int sz = s.tree[t].size;
        for (int p = 0; p < 2 * sz - 1; ++p) {
            int a = s.at(t, p), as = s.tree[a].size;
            for (int q = 1; q < 2 * as - 1; ++q) {
                int g = s.at(a,q), cost = as - s.tree[g].size;
                if (cost > 6) continue;
                int u = a;
                for (int size = sz + cost; size <= n; size += cost) {
                    u = s.replace(a, q, u);
                    if (u < 0) return;
                    int x = s.replace(t,p,u);
                    evaluate(x);
                    if (x >= 0 && size < n) evaluate(s.app(x, likely ^ 1));
                }
            }
            if (!(p & 7) && !live()) return;
        }
    }
    // Search application spines under several different continuations. The
    // prefix survives when it is useful as a function, even at zero standalone
    // cost. Side branches include compact functions as well as single leaves.
    void spines(uint64_t workPerLayer) {
        using Layer = array<array<Beam,5>,2>;
        vector<Layer> beam(n+1);
        uint64_t start = effort();
        auto value = [&](int t) -> double {
            if (t < 0 || s.tree[t].size > n) return -1.;
            evaluate(t);
            return s.tree[t].score;
        };
        auto offer = [&](int t) {
            if (t < 0 || s.tree[t].size > n) return;
            int size = s.tree[t].size;
            double bare = value(t), late = -1, early = -1, side = -1;
            if (size < n) {
                int tail = t;
                for (int j = 0; j < min(4,n-size); ++j) {
                    int stop = s.app(tail,likely^1);
                    double v = value(stop);
                    if (j == 0) early = v;
                    late = max(late,v);
                    if (j <= 1 && stop >= 0 && size+j+2 <= n)
                        early = max(early,value(s.app(stop,likely)));
                    tail = s.app(tail,likely);
                    side = max(side,value(tail));
                }
                if (req >= 0 && size + s.tree[req].size <= n) {
                    int x = s.app(t,req);
                    early = max(early,value(x));
                    if (size + s.tree[req].size < n) late = max(late,value(s.app(x,likely)));
                }
            }
            double rankings[] = {bare,late,early,side,s.tree[t].volume};
            auto& bank = beam[size][s.tree[t].required];
            for (int j = 0; j < 5; ++j) {
                uint32_t noise = hashPair(t,73+j);
                bank[j].offer({t,rankings[j]+1e-9*(noise&32767),uint32_t(t)},16);
            }
        };
        offer(likely); offer(likely^1);
        if (req >= 0) offer(req);
        for (auto& g : duplicators.rows) offer(g.id);
        for (int size = 1; size < n && live(); ++size) {
            auto& layer = beam[size];
            uint64_t budget = start + workPerLayer*size;
            for (int rank = 0; rank < 7; ++rank) {
                if (rank > 0 && effort() >= budget) break;
                vector<int> parents;
                for (int need = 0; need <= int(req>=0); ++need) {
                    for (auto& b : layer[need]) if (rank < int(b.rows.size())) {
                        int t = b.rows[rank].id;
                        if (find(parents.begin(),parents.end(),t) == parents.end()) parents.push_back(t);
                    }
                }
                if (parents.empty()) break;
                for (int t : parents) {
                    for (int g : {likely, likely^1, s.app(likely,likely), req}) {
                        if (g < 0 || size+s.tree[g].size > n || (rank>5 && g==(likely^1))) continue;
                        offer(s.app(t,g)); offer(s.app(g,t));
                    }
                    if (rank < 4) {
                        int g = gadget();
                        if (size+s.tree[g].size <= n) { offer(s.app(t,g)); offer(s.app(g,t)); }
                    }
                    if (!live()) return;
                }
            }
        }
    }
    // A path keeps the mandatory subtree (or a chosen atom) intact. Each
    // branch places another subtree on the left or the right of that path.
    struct Branch { int side; bool left; };
    using Path = vector<Branch>;
    vector<int> pure[9];
    Beam anchors[25][4], caps[9];

    void seedAnchors() {
        for (auto& row:pure) row.clear();
        for (auto& layer:anchors) for (auto& bin:layer) bin.rows.clear();
        for (auto& bin:caps) bin.rows.clear();
        pure[1]={likely};
        for (int k=2;k<=8;++k)
            for (int i=1;i<k;++i) for(int a:pure[i]) for(int b:pure[k-i])
                pure[k].push_back(s.app(a,b));
    }
    // Extract outer contexts that turn modest pieces into expensive complete
    // programs. They also test pieces that are poor when run by themselves.
    void learnCaps(int t) {
        if (t<0 || s.tree[t].score<1) return;
        int sz=s.tree[t].size;
        for (int p=1;p<2*sz-1;++p) {
            int x=s.at(t,p), cost=sz-s.tree[x].size;
            if (cost>8 || (req>=0 && !s.tree[x].required)) continue;
            int c=s.replace(t,p,2);
            if (c<0) continue;
            evaluate(x);
            double v=s.tree[t].score, base=max(0.f,s.tree[x].score);
            caps[cost].offer({c,log2(1.+v)-.65*log2(1.+base),uint32_t(c)},14);
        }
    }
    float value(int t, bool retry=false) {
        if (t<0 || s.tree[t].size>n) return -1;
        evaluate(t);
        if (retry && s.tree[t].level<1) evaluate(t,1);
        return s.tree[t].score;
    }
    void probeAnchor(int t, bool thorough) {
        if (t<0 || s.tree[t].size>n) return;
        int sz=s.tree[t].size, room=n-sz;
        double bare=value(t,thorough && !rng.pick(3)), late=-1, outside=-1;
        if (thorough && room) {
            int left=s.app(t,likely), right=s.app(likely,t);
            outside=max(value(right),value(s.app(likely^1,t)));
            late=max(value(left),value(s.app(t,likely^1)));
            if (room>=2) {
                late=max(late,double(value(s.app(left,likely^1))));
                outside=max(outside,double(value(s.app(right,likely))));
            }
            for (int k=0;k<4;++k) {
                auto& b=caps[1+rng.pick(min(8,room))];
                if (!b.rows.empty()) {
                    int c=b.sample(rng);
                    outside=max(outside,double(value(s.fillHole(c,t),!rng.pick(6))));
                    break;
                }
            }
        }
        double scores[]={bare,late,outside,s.tree[t].volume+.1*bare};
        uint32_t sig=s.tree[t].normalKey;
        for (int j=0;j<4;++j) if (scores[j]>0)
            anchors[sz][j].offer({t,scores[j],sig ? sig : uint32_t(t)},14);
    }
    int anchorParent() {
        if (!rng.pick(8)) return best;
        int lo=req>=0 ? s.tree[req].size : 1;
        for (int j=0;j<8;++j) {
            int sz=lo+rng.pick(n-lo+1);
            if (rng.pick(3)) sz=max(sz,lo+rng.pick(n-lo+1));
            int metric=rng.pick(4);
            auto& a=anchors[sz][metric];
            if (!a.rows.empty() && rng.pick(3)) return a.sample(rng);
            auto& cell=cells[req>=0][sz];
            auto& b=metric==3 ? cell.volume : metric==1 ? cell.applied : cell.steps;
            if (!b.rows.empty()) return b.sample(rng);
        }
        return best;
    }
    int unpackPath(int t, Path& path) {
        while (t>=3 && t!=req) {
            int a=s.tree[t].l, b=s.tree[t].r;
            bool left;
            if (req>=0 && (s.tree[a].required || s.tree[b].required))
                left=!s.tree[b].required || (s.tree[a].required && rng.pick(2));
            else {
                int am=likely ? s.tree[a].size-s.tree[a].ones : s.tree[a].ones;
                int bm=likely ? s.tree[b].size-s.tree[b].ones : s.tree[b].ones;
                if (am+bm && rng.pick(5)) left=rng.pick(am+bm)<am;
                else left=rng.pick(s.tree[t].size)<s.tree[a].size;
            }
            path.push_back({left ? b : a,!left});
            t=left ? a : b;
        }
        reverse(path.begin(),path.end());
        return t;
    }
    int sideTerm(int room, const Path& other) {
        int k=1+rng.pick(min(8,room));
        if (rng.pick(3)) k=min(k,1+rng.pick(min(6,room)));
        if (!other.empty() && !rng.pick(3)) {
            int g=other[rng.pick(int(other.size()))].side;
            if (s.tree[g].size<=room) return g;
        }
        if (!rng.pick(8)) return piece(k);
        if (!rng.pick(12)) return likely^1;
        return pure[k][rng.pick(int(pure[k].size()))];
    }
    void buildPath(int t, const Path& path, bool prefixes) {
        for (auto b:path) {
            if (b.side<0 || s.tree[t].size+s.tree[b.side].size>n) break;
            t=b.left ? s.app(b.side,t) : s.app(t,b.side);
            if (t<0) return;
            if (prefixes) probeAnchor(t,false);
        }
        probeAnchor(t,true);
    }
    void breedPath() {
        int t=anchorParent(), donor=anchorParent();
        if (t<0 || donor<0) return;
        Path p,d;
        int atom=unpackPath(t,p);
        unpackPath(donor,d);
        int len=int(p.size()), size=s.tree[t].size;
        if (req>=0 && atom!=req) return;
        for (int j=0;j<18 && live();++j) {
            Path child=p;
            int at=rng.pick(len+1), op=rng.pick(8);
            if (op==0 && len) {
                int a=rng.pick(len), b=rng.pick(len);
                swap(child[a],child[b]);
                if (!rng.pick(2)) child[a].left=!child[a].left;
            } else if (op==1 && len>=2) {
                int a=rng.pick(len-1), b=a+1+rng.pick(len-a-1);
                reverse(child.begin()+a,child.begin()+b+1);
            } else if (op<=3 && len) {
                int a=rng.pick(len), room=n-size+s.tree[child[a].side].size;
                child[a]={sideTerm(room,d),bool(rng.pick(2))};
                if (j%3==0 && len>2) child.erase(child.begin()+rng.pick(len));
            } else if (op==4 && !d.empty()) {
                int a=rng.pick(int(d.size())), b=a+1+rng.pick(int(d.size())-a);
                if (at<len && rng.pick(2)) child.erase(child.begin()+at,child.begin()+at+1+rng.pick(len-at));
                child.insert(child.begin()+at,d.begin()+a,d.begin()+b);
            } else if (op==5 && len>=2) {
                int a=rng.pick(len-1), x=child[a].side,y=child[a+1].side;
                int joined=rng.pick(2) ? s.app(x,y) : s.app(y,x);
                if (joined<0) return;
                child[a]={joined,bool(rng.pick(2))}; child.erase(child.begin()+a+1);
            } else if (op==6 && len) {
                int a=rng.pick(len), x=child[a].side;
                if (x<3) child[a].left=!child[a].left;
                else {
                    child[a].side=s.tree[x].l;
                    child.insert(child.begin()+a+1,{s.tree[x].r,bool(rng.pick(2))});
                }
            } else {
                int room=n-size;
                if (room<1 && len) {
                    int pos=rng.pick(len); room+=s.tree[child[pos].side].size;
                    child.erase(child.begin()+pos); at=min(at,int(child.size()));
                }
                if (room<1) continue;
                int x=sideTerm(room,d);
                if (x<0) continue;
                Branch b{x,bool(rng.pick(2))};
                child.insert(child.begin()+at,1+rng.pick(min(4,room/s.tree[x].size)),b);
            }
            buildPath(atom,child,j%4==0);
        }
    }
    // Keep a proven parent's reduction graph in the large arena. A neighbor
    // pays only for nodes it adds to that graph. Its total, possibly much
    // larger, computation is still counted exactly from the cached costs.
    void heatNeighborhood(int t) {
        if (t<0) return;
        int size=s.tree[t].size;
        if (size<4 || s.tree[t].score<8) return;
        heavy.reset();
        heavy.start(min(vmax,250000),4);
        heavy.collecting=false;
        int root=heavy.load(s,t);
        if (root<0 || heavy.normal(root)) return;
        int cost=int(heavy.nodes.size());
        int grant=max(850,min(22000,400+cost/3));
        auto test=[&](int candidate) {
            if (candidate<0 || Clock::now()>=end || heavy.stopped) return;
            auto& prog=s.tree[candidate];
            if (prog.level>=8 || prog.size>n || (req>=0 && !prog.required)) return;
            if (int(heavy.nodes.size())+grant+64>=heavy.capacity) return;
            heavy.start(grant,1);
            int x=heavy.load(s,candidate);
            if (x>=0 && !heavy.normal(x)) accept(candidate,cost<3000 ? 1 : 2,heavy,x);
        };
        vector<int> pieces={likely,likely^1,s.app(likely,likely)};
        if (req>=0) pieces.push_back(req);
        for (int p=0;p<2*size-1;++p) {
            int x=s.at(t,p);
            if (s.tree[x].size<=6 && find(pieces.begin(),pieces.end(),x)==pieces.end())
                pieces.push_back(x);
        }
        int offset=rng.pick(2*size-1);
        for (int j=0;j<2*size-1 && live();++j) {
            int p=(offset+j)%(2*size-1), x=s.at(t,p), old=s.tree[x].size;
            int available=n-size+old;
            if (x>=3) {
                auto u=s.tree[x];
                test(s.replace(t,p,s.app(u.r,u.l)));
                if (u.r>=3) test(s.replace(t,p,s.app(s.app(u.l,s.tree[u.r].l),s.tree[u.r].r)));
                if (u.l>=3) test(s.replace(t,p,s.app(s.tree[u.l].l,s.app(s.tree[u.l].r,u.r))));
                for (int side:{0,1}) {
                    int keep=side ? u.l : u.r, moved=side ? u.r : u.l;
                    int base=s.replace(t,p,keep);
                    if (base<0 || s.tree[moved].size>7) continue;
                    for (int q=0;q<2*s.tree[base].size-1;++q) {
                        int a=s.at(base,q);
                        test(s.replace(base,q,s.app(a,moved)));
                        test(s.replace(base,q,s.app(moved,a)));
                        if (heavy.stopped || int(heavy.nodes.size())+grant+64>=heavy.capacity) return;
                    }
                }
            }
            for (int g:pieces) {
                int gs=s.tree[g].size;
                if (gs<=available) test(s.replace(t,p,g));
                if (gs>n-size) continue;
                for (int left:{0,1}) {
                    int repeated=x;
                    for (int sz=size+gs;sz<=n;sz+=gs) {
                        repeated=left ? s.app(g,repeated) : s.app(repeated,g);
                        if (repeated<0) break;
                        test(s.replace(t,p,repeated));
                    }
                }
            }
            if (int(heavy.nodes.size())+grant+64>=heavy.capacity) return;
        }
    }
    void deepNeighbors() {
        vector<int> visited;
        for (int j=0;live();++j) {
            if (int(s.tree.size())>Syntax::maxTrees-50000) { compact(); visited.clear(); }
            int t=best;
            if (j && (j%4!=0 || find(visited.begin(),visited.end(),t)!=visited.end())) {
                int lo=max(4,n/2-2), k=lo+rng.pick(n-lo+1);
                auto& b=cells[req>=0][k].steps;
                if (b.rows.empty()) continue;
                t=b.rows[rng.pick(min(5,int(b.rows.size())))].id;
            }
            if (find(visited.begin(),visited.end(),t)!=visited.end()) {
                if (j%100==99) break;
                continue;
            }
            visited.push_back(t);
            heatNeighborhood(t);
        }
    }


    void anchorSearch(Clock::time_point stop) {
        auto anchorBegin=Clock::now();
        auto deepAt=anchorBegin+(stop-anchorBegin)*57/100;
        beganAnchors=true;
        int warmLeaves=maxLeaves;
        if (targetLeaves) maxLeaves=targetLeaves;
        n=maxLeaves; end=stop;
        for (auto* r:{&light,&heavy,&eager,&symbolic}) { r->end=stop; r->stopped=false; }
        if (int(s.tree.size())>Syntax::maxTrees-60000) compact();
        for (auto [id,stage]:deferred) {
            evaluate(id,stage);
            if (!live()) return;
        }
        deferred.clear();
        if (n>warmLeaves && solved && live()) {
            // Lift the shorter record through the repeated contexts already in
            // its syntax before using the longer budget for fresh exploration.
            int foundation=best;
            extrapolate(foundation);
            if (live()) expand(foundation);
        }
        seedAnchors();
        for (int size=4;size<=n;++size) {
            auto& b=cells[req>=0][size].steps;
            if (!b.rows.empty()) learnCaps(b.rows.front().id);
        }
        int atom=req>=0 ? req : likely^1;
        for (int k=1;k<=min(8,1+n-s.tree[atom].size);++k) {
            for (int bg:pure[k]) {
                for (int p=0;p<2*k-1;++p) if (s.at(bg,p)<2) {
                    int t=s.replace(bg,p,atom);
                    probeAnchor(t,k<=6);
                }
                if (!live()) return;
            }
        }
        for (int i=0;live();++i) {
            if (int(s.tree.size())>Syntax::maxTrees-50000) { compact(); seedAnchors(); }
            if ((i&7)==0 && Clock::now()>=deepAt && (expensiveRecord || logCount(record)>45)) {
                deepNeighbors();
                break;
            }
            if ((i&7)==0) learnCaps(anchorParent());
            breedPath();
            for (int j=0;j<12 && live();++j) if (!promote()) break;
        }
    }


    // Vary a shared definition at several call sites at once. The leaf test is
    // done on the expanded tree, including each chosen occurrence separately.
    int replaceCopies(int t, int old, int replacement, unsigned mask, int& seen) {
        if (t==old) return (mask>>(seen++) & 1u) ? replacement : old;
        if (s.tree[t].size<=s.tree[old].size) return t;
        int l=replaceCopies(s.tree[t].l,old,replacement,mask,seen);
        int r=replaceCopies(s.tree[t].r,old,replacement,mask,seen);
        return s.app(l,r);
    }
    void refineShared(int t) {
        int size=s.tree[t].size;
        vector<pair<int,int>> parts;
        for (int p=0;p<2*size-1;++p) {
            int id=s.at(t,p);
            auto it=find_if(parts.begin(),parts.end(),[&](auto v){return v.first==id;});
            if (it==parts.end()) parts.push_back({id,1});
            else ++it->second;
        }
        for (int i=0;i<int(parts.size());++i) {
            auto [x,count]=parts[i];
            if (count<2) continue;
            int k=s.tree[x].size;
            vector<int> repl;
            for (auto [v,c]:parts) if (v!=x && s.tree[v].size<=k+max(0,n-size))
                repl.push_back(v);
            if (k<=5) {
                int sz=min(min(k+1,5),k+n-size);
                for (int j=max(1,k-1);j<=sz;++j) {
                    auto& a=small[j];
                    if (a.empty()) continue;
                    int offset=rng.pick(int(a.size()));
                    for (int b=0;b<min(45,int(a.size()));++b)
                        repl.push_back(a[(offset+b)%a.size()]);
                }
            }
            if (x>=3) {
                auto u=s.tree[x];
                repl.push_back(s.app(u.r,u.l));
                if (u.l>=3) repl.push_back(s.app(s.tree[u.l].l,s.app(s.tree[u.l].r,u.r)));
                if (u.r>=3) repl.push_back(s.app(s.app(u.l,s.tree[u.r].l),s.tree[u.r].r));
            }
            unsigned full=(1u<<count)-1u, half=full>>(count/2);
            for (int y:repl) {
                if (y<0 || y==x) continue;
                for (unsigned mask:{full, full&0x555555u, full&0xaaaaaau, half, full^half}) {
                    int swaps=__builtin_popcount(mask);
                    if (!swaps || size+swaps*(s.tree[y].size-k)>n) continue;
                    int seen=0, v=replaceCopies(t,x,y,mask,seen);
                    if (v<0 || (req>=0 && !s.tree[v].required)) continue;
                    evaluate(v);
                    if (s.tree[v].level<1 && (mask==full || !rng.pick(5))) evaluate(v,1);
                }
                if (!live()) return;
            }
        }
    }
    void finishShared(Clock::time_point stop) {
        if (!solved || maxLeaves<=8 || Clock::now()>=stop) return;
        n=maxLeaves; end=stop;
        for (auto* e:{&light,&heavy,&eager,&symbolic}) { e->end=stop; e->stopped=false; }
        for (int iter=0;live();++iter) {
            if (int(s.tree.size())>Syntax::maxTrees-45000) compact();
            int size=n-rng.pick(min(8,n-2));
            auto& b=cells[req>=0][size].steps;
            int t=(iter%3==0 || b.rows.empty()) ? best : b.sample(rng);
            if (iter%5==4) extrapolate(t); else refineShared(t);
            if (iter%3==1 && live()) polish();
            for (int j=0;j<10 && live();++j) if (!promote()) break;
        }
    }


    void findFeasible() {
        if (solved || req < 0) return;
        vector<vector<int>> contexts(7);
        contexts[0] = {req};
        for (int extra = 1; extra <= min(6,n-s.tree[req].size); ++extra)
            for (int j = 1; j <= extra; ++j)
                for (int arg : small[j]) for (int sub : contexts[extra-j]) {
                    for (int t : {s.app(arg,sub),s.app(sub,arg)}) {
                        if (t < 0) return;
                        contexts[extra].push_back(t);
                        evaluate(t);
                        if (solved || (!(contexts[extra].size()&255) && !live())) return;
                    }
                }
    }
    bool improveIsland() {
        int lo = max(4, n / 2 - 2);
        bool need = req >= 0 && rng.pick(5) != 0;
        if (need) lo = max(lo, s.tree[req].size);
        int sz = lo + rng.pick(n - lo + 1);
        auto& c = cells[need][sz];
        Beam& pool = rng.pick(6) ? c.steps : c.volume;
        for (int tries = 0; tries < 5 && !pool.rows.empty(); ++tries) {
            int t = tries == 0 && !rng.pick(2) ? pool.rows.front().id : pool.sample(rng);
            auto& flag = s.tree[t].explored;
            if (flag >= 4) continue;
            int mode = flag++;
            if (mode == 0 && sz < n) extrapolate(t);
            else if (mode == 2) changeLabels(t);
            else neighborhood(t, mode == 3);
            return true;
        }
        return false;
    }
    void run() {
        int full = n;
        auto finish=end;
        if ((broadRules || targetLeaves>n) && n>8) {
            end=begin+(end-begin)*(targetLeaves>n ? 70 : 80)/100;
            for (auto* r:{&light,&heavy,&eager,&symbolic}) r->end=end;
        }
        int easy = min(n, max(12, req < 0 ? 0 : s.tree[req].size + 6));
        n = easy;
        evaluate(best);
        evaluate(0); evaluate(1);
        small[1] = {likely, 1 - likely};
        if (req >= 0) {
            for (int h = 0; h < 2; ++h) {
                for (int j = 0; j < light.rules.arity[h]; ++j) {
                    int t = h;
                    for (int i = 0; i < light.rules.arity[h]; ++i)
                        t = s.app(t, i == j ? req : likely);
                    evaluate(t);
                }
            }
        }
        int enumTo = n == 8 ? 8 : 6;
        for (int k = 2; k <= enumTo; ++k) {
            for (int j = 1; j < k; ++j)
                for (int l : small[j]) for (int r : small[k-j]) {
                    int id = s.app(l, r);
                    small[k].push_back(id); evaluate(id);
                    if ((small[k].size() & 255) == 0 && !live()) return;
                }
        }
        findFeasible();
        double total = chrono::duration<double, milli>(end - begin).count();
        if (n > 8) {
            findGadgets();
            assessOpen(2);
            for (int sz = 1; sz <= 4; ++sz)
                for (int x : small[sz]) {
                    assessOpen(s.app(x,2)); assessOpen(s.app(2,x));
                }
            homogeneous(total >= 2200 ? 9 : 8);
        }
        for (int size = 2; size <= n; ++size) {
            for (int i = 0; i < 230; ++i) {
                int a = 1 + rng.pick(size - 1), b = size - a;
                int l = piece(a), r = piece(b);
                int t = s.app(l, r);
                if (req >= 0 && i % 2) t = includeReq(t);
                evaluate(t);
                if ((i & 63) == 0 && !live()) return;
            }
        }
        for (int size = 3; size < n && live(); ++size) {
            for (int need = 0; need <= int(req >= 0); ++need) {
                auto& cell = cells[need][size];
                vector<int> seeds;
                for (auto* b : {&cell.steps, &cell.volume})
                    for (int i = 0; i < min(4, int(b->rows.size())); ++i)
                        seeds.push_back(b->rows[i].id);
                for (int t : seeds) { expand(t); if (!live()) return; }
            }
        }
        if (full > 8 && live()) {
            n = full;
            spines(total >= 2200 ? 480000 : 100000);
            n = easy;
        }
        uint64_t initialWork = effort();
        for (int batch = 0; live(); ++batch) {
            if (full>8 && n==full && (batch&7)==0) {
                // Candidate count covers the work on cheap or already known
                // terms. Fixed work checkpoints keep a clock tick from picking
                // a different population halfway through a generation.
                uint64_t budgetMs=chrono::duration_cast<chrono::milliseconds>(finish-begin).count();
                uint64_t work=effort()+160*trials;
                uint64_t target=budgetMs*(broadRules ? 24000 : expensiveRecord ? 37500 : 33500);
                uint64_t sinceGain=work-lastGainWork;
                if (work>=target && (broadRules || sinceGain>budgetMs*3600 ||
                                      work>target+budgetMs*4200)) break;
                if (!broadRules && Clock::now()>begin+(finish-begin)*92/100) break;
            }
            uint64_t used = effort()-initialWork;
            int next = used < 1500000 && batch < 65 ? easy :
                       used < 3600000 && batch < 160 ? min(full,easy+3) :
                       used < 6500000 && batch < 290 ? min(full,easy+6) : full;
            if (next > n) {
                int old = n;
                n = next;
                for (int i = max(3,old-5); i <= old; ++i)
                    for (int need = 0; need <= int(req>=0); ++need)
                        for (auto& x : cells[need][i].steps.rows) s.tree[x.id].explored = 0;
            }
            if (int(s.tree.size()) > Syntax::maxTrees - 70000) compact();
            for (int k = 0; k < 30; ++k) generate();
            repeatContext();
            macros();
            for (int i = 0; i < 7; ++i) composeOpen();
            crossover();
            repair();
            redexFamily();
            if (!(batch&1)) {
                evolveNiche();
                evolveNiche();
            }
            for (int i = 0; i < 8 && !harvested.empty(); ++i) {
                int t = harvested.back(); harvested.pop_back();
                evaluate(t);
            }
            if (rng.pick(12) == 0) {
                int t = parent();
                if (t >= 0) {
                    algebra(t);
                    equivalent(t);
                }
            }
            if ((used > 14000000 || batch > 600) && rng.pick(3) != 0) polish();
            if (!rng.pick(5)) improveIsland();
            if (!todo[0].empty() || !todo[1].empty()) {
                for (int j = 0; j < 24 && live(); ++j) if (!promote()) break;
            }
        }
        if (full>8) anchorSearch(finish);
    }
};

static string clean(string s) {
    s.erase(remove_if(s.begin(), s.end(), [](char c){ return c <= ' '; }), s.end());
    return s;
}
static string flipped(string s) {
    for (char& c : s) {
        if (c == 'S') c = 'K';
        else if (c == 'K') c = 'S';
    }
    return s;
}

// With two unary rules the only possible finite values are the two atoms.
// A terminating application has cost A + B*t: the argument takes t steps
// each time it is demanded. An unknown argument can still be erased.
struct UnaryValue {
    int head=2;
    long double base=0, uses=0;
};
static int solveUnary(Syntax& s, const Rules& rule, int budget, int vmax, Clock::time_point stop) {
    UnaryValue table[2][3];
    auto apply=[&](UnaryValue f, UnaryValue x) -> UnaryValue {
        if (f.head==2) return {};
        auto action=table[f.head][x.head];
        if (action.head==2) action=table[f.head][2];
        if (action.head==2) return {};
        return {action.head,f.base+action.base+action.uses*x.base,
                            f.uses+action.uses*x.uses};
    };
    // Only publish finite derivations. A computation that already finishes
    // with an unknown argument is independent of the eventual argument value.
    for (int pass=0;pass<7;++pass) {
        bool changed=false;
        for (int h=0;h<2;++h) for (int arg=0;arg<3;++arg) {
            if (table[h][arg].head!=2) continue;
            vector<UnaryValue> vars(6);
            vars[0]={arg,0,arg==2 ? 0.L : 1.L};
            vars[4]={0,0,0}; vars[5]={1,0,0};
            for (auto [l,r]:rule.ops[h]) vars.push_back(apply(vars[l],vars[r]));
            auto v=vars[rule.result[h]];
            if (v.head!=2) {
                ++v.base; table[h][arg]=v; changed=true;
            }
        }
        if (!changed) break;
    }
    auto denotation=[&](auto&& self,int t) -> UnaryValue {
        if (t<2) return {t,0,0};
        return apply(self(self,s.tree[t].l),self(self,s.tree[t].r));
    };
    struct Choice { int tree=-1; UnaryValue value; };
    Choice dp[25][2][3];
    for (int t=0;t<2;++t) dp[1][s.tree[t].required][t]={t,{t,0,0}};
    int req=s.requirement;
    if (req>=0) {
        UnaryValue v=denotation(denotation,req);
        dp[s.tree[req].size][1][v.head]={req,v};
    }
    int best=-1;
    long double optimum=-1;
    for (int size=1;size<=budget;++size) {
        for (int i=1;i<size;++i) for (int a=0;a<=int(req>=0);++a)
            for (auto l:dp[i][a]) if (l.tree>=0)
                for (int b=0;b<=int(req>=0);++b)
                    for (auto r:dp[size-i][b]) if (r.tree>=0) {
                        UnaryValue v=apply(l.value,r.value);
                        if (!isfinite(v.base)) return -1;
                        auto& slot=dp[size][a|b][v.head];
                        if (slot.tree<0 || v.base>slot.value.base)
                            slot={s.app(l.tree,r.tree),v};
                    }
        for (int h=0;h<2;++h) {
            auto& c=dp[size][req>=0][h];
            if (c.tree>=0 && c.value.base>optimum) { best=c.tree; optimum=c.value.base; }
        }
    }
    if (best<0 || Clock::now()>=stop) return -1;
    Reducer cold(rule,vmax,stop);
    cold.start(vmax,4);
    int root=cold.load(s,best);
    if (root<0 || cold.normal(root)) return -1;
    double target=double(log2l(1.L+optimum));
    return abs(logCount(cold.nodes[root].ns)-target) <= 1.e-8*(1.+target) ? best : -1;
}


int main() {
    auto start = Clock::now();
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, vmax, tl;
    Rules rule;
    if (!(cin >> n >> rule.arity[0] >> rule.arity[1] >> vmax >> tl)) return 0;
    string skip, rhs[2], req;
    getline(cin, skip); getline(cin, rhs[0]); getline(cin, rhs[1]); getline(cin, req);
    rhs[0] = clean(rhs[0]); rhs[1] = clean(rhs[1]); req = clean(req);
    // Both spellings of an isomorphic input follow the same search trajectory.
    auto key = [](int a, const string& x, int b, const string& y, const string& z) {
        return to_string(a) + x + ":" + to_string(b) + y + ":" + z;
    };
    bool swapNames = key(rule.arity[1], flipped(rhs[1]), rule.arity[0], flipped(rhs[0]), flipped(req))
                   < key(rule.arity[0], rhs[0], rule.arity[1], rhs[1], req);
    if (swapNames) {
        swap(rule.arity[0], rule.arity[1]);
        swap(rhs[0], rhs[1]); rhs[0] = flipped(rhs[0]); rhs[1] = flipped(rhs[1]);
        req = flipped(req);
    }
    for (int h = 0; h < 2; ++h) {
        int p = 0;
        rule.result[h] = rule.read(h, rhs[h], p);
        for (int c : rule.occurrences[h]) rule.copies[h] += max(0, c - 1);
    }
    Syntax syntax;
    if (req != "-" && !req.empty()) {
        int p = 0, t = syntax.parse(req, p);
        syntax.requirement = t; syntax.tree[t].required = true;
        if (syntax.tree[t].size == n) {
            cout << syntax.print(t, swapNames) << '\n';
            return 0;
        }
    }
    if (rule.arity[0]==1 && rule.arity[1]==1) {
        int t=solveUnary(syntax,rule,n,vmax,start+chrono::milliseconds(max(5,tl/8)));
        if (t>=0) {
            cout << syntax.print(t,swapNames) << '\n';
            return 0;
        }
    }
    auto end = start + chrono::milliseconds(max(1, int(tl * .925) - 8));
    int freeLeaves=n-(syntax.requirement<0 ? 0 : syntax.tree[syntax.requirement].size-1);
    int warmLeaves=n;
    bool projection=rule.result[0]<4 || rule.result[1]<4;
    if (freeLeaves>=21 && projection && max(rule.ops[0].size(),rule.ops[1].size())<=3)
        warmLeaves=n-n/6;
    Search search(warmLeaves,vmax,syntax,rule,start,end);
    search.targetLeaves=n;
    search.run();
    if (n>8 && !search.beganAnchors && Clock::now()<end) search.anchorSearch(end);
    auto finish=start+chrono::milliseconds(max(1,int(tl*(tl>=1500 ? .957 : .92))-8));
    search.finishShared(finish);
    cout << syntax.print(search.best, swapNames) << '\n';
    return 0;
}
