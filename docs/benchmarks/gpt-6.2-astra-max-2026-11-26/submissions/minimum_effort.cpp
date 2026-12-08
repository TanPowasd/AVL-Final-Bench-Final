#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <limits>
#include <map>
#include <numeric>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

constexpr int LIMIT = 1000000000;
constexpr int MOD = 1000000007;

class Input {
    char buf[65536];
    int at = 0, size = 0;
    int get() {
        if (at == size) {
            size = int(fread(buf, 1, sizeof(buf), stdin));
            at = 0;
            if (!size) return -1;
        }
        return buf[at++];
    }
public:
    int integer() {
        int c = get(), value = 0;
        while (c >= 0 && c <= ' ') c = get();
        while (c >= '0' && c <= '9') {
            value = value * 10 + c - '0';
            c = get();
        }
        return value;
    }
};

struct Record { int owner, score, time; };
struct Bounds { int lo, hi, prev; }; // Non-increasing along each chain.
struct Term { int plus, minus, base; }; // Exponent = base + x[plus] - x[minus].

int powmod(int exponent) {
    long long value = 1, p = 2;
    for (; exponent; exponent >>= 1, p = p * p % MOD)
        if (exponent & 1) value = value * p % MOD;
    return int(value);
}

class DSU {
    vector<int> parent;
public:
    explicit DSU(int n) : parent(n) { iota(parent.begin(), parent.end(), 0); }
    int find(int a) {
        while (a != parent[a]) a = parent[a] = parent[parent[a]];
        return a;
    }
    void join(int a, int b) { parent[find(a)] = find(b); }
};

// Binary digits of a sum of powers, independent of the largest exponent.
vector<int> digits(vector<int> values) {
    sort(values.begin(), values.end());
    vector<int> bits;
    size_t i = 0;
    int carry = 0, e = 0;
    while (i < values.size() || carry) {
        if (!carry) e = values[i];
        while (i < values.size() && values[i] == e) { ++carry; ++i; }
        if (carry & 1) bits.push_back(e);
        carry >>= 1;
        ++e;
    }
    return bits;
}

// Along a common shift t the variable part is A*2^t + B*2^(-t).
int bestShift(vector<int> rising, vector<int> falling, int lo, int hi) {
    if (lo >= hi || falling.empty()) return lo;
    if (rising.empty()) return hi;
    const auto a = digits(std::move(rising)), b = digits(std::move(falling));
    const int diff = b.back() - a.back();
    int step = diff >= 0 ? diff / 2 : -((1 - diff) / 2);
    if (diff != 2 * step && step >= lo && step < hi) {
        int i = int(a.size()) - 1, j = int(b.size()) - 1;
        while (i >= 0 && j >= 0 && a[i] + (long long)diff == b[j]) { --i; --j; }
        if (j >= 0 && (i < 0 || a[i] + (long long)diff < b[j])) ++step;
    }
    return clamp(step, lo, hi);
}

// Exact min-cut with power-of-two capacities. Descending blocks expose at most
// 36 new bits per arc. A zero residual cut from the preceding block bounds
// the additional flow, so enormous residual capacities can be saturated.
class Cut {
    using Cap = uint64_t;
    static constexpr Cap INF = Cap(1) << 61;
    struct Edge { int to, next; Cap cap; };
    struct Digit { int exponent, arc; };
    vector<int> head, level, cursor, queue;
    vector<Edge> edges;
    vector<Digit> additions;
    int src, sink;
    int add(int u, int v, Cap c) {
        int id = int(edges.size());
        edges.push_back({v, head[u], c}); head[u] = id;
        edges.push_back({u, head[v], 0}); head[v] = id + 1;
        return id;
    }
    bool bfs() {
        fill(level.begin(), level.end(), -1);
        int read = 0, end = 0;
        queue[end++] = src;
        level[src] = 0;
        while (read < end) {
            const int u = queue[read++];
            for (int e = head[u]; e >= 0; e = edges[e].next) {
                const int v = edges[e].to;
                if (edges[e].cap && level[v] == -1) {
                    level[v] = level[u] + 1;
                    queue[end++] = v;
                }
            }
        }
        return level[sink] >= 0;
    }
    Cap send(int u, Cap flow) {
        if (u == sink) return flow;
        Cap sent = 0;
        for (int &id = cursor[u]; id >= 0; id = edges[id].next) {
            Edge &e = edges[id];
            if (!e.cap || level[e.to] != level[u] + 1) continue;
            const Cap d = send(e.to, min(e.cap, flow - sent));
            if (d) {
                if (e.cap != INF) e.cap -= d;
                if (edges[id ^ 1].cap != INF) edges[id ^ 1].cap += d;
                sent += d;
                if (sent == flow) break;
            }
        }
        return sent;
    }
public:
    explicit Cut(int n) : head(n + 2, -1), level(n + 2), cursor(n + 2),
                          queue(n + 2), src(0), sink(n + 1) {}
    void hard(int u, int v) { add(u, v, INF); }
    void power(int u, int v, int exponent) {
        if (u != v) additions.push_back({exponent, add(u, v, 0)});
    }
    vector<char> solve() {
        sort(additions.begin(), additions.end(), [](auto a, auto b) {
            return a.exponent > b.exponent;
        });
        size_t i = 0;
        int previous = -1;
        while (i < additions.size()) {
            const int low = max(0, additions[i].exponent - 35);
            if (previous >= 0) {
                const int shift = min(61, previous - low);
                for (auto &e : edges)
                    if (e.cap) e.cap = e.cap >= (INF >> shift) ? INF : (e.cap << shift);
            }
            while (i < additions.size() && additions[i].exponent >= low) {
                const auto [exp, arc] = additions[i++];
                if (edges[arc].cap < INF) edges[arc].cap += Cap(1) << (exp - low);
            }
            while (bfs()) { cursor = head; send(src, INF); }
            previous = low;
        }
        if (previous == -1) bfs();
        vector<char> chosen(head.size());
        for (int j = 0; j < int(head.size()); ++j) chosen[j] = level[j] >= 0;
        chosen[0] = false;
        return chosen;
    }
};

static int exponentAt(const Term &e, const vector<int> &x) {
    return int((long long)e.base + x[e.plus] - x[e.minus]);
}

// On a path, the exponent of an edge is an increment of a prefix sum (after
// adding the edge constants). The marginal price for changing e to e+1 is
// 2^e. Convolution merges two sorted marginal-price lists. A bound on the
// next prefix removes the cheapest or dearest units. Store entire price runs
// as endpoint differences, so a billion successive exponents cost two keys.
bool minimizePath(const vector<Bounds> &v, const vector<Term> &terms, vector<int> &answer) {
    const int n = int(v.size())-1;
    if (int(terms.size()) != n+1) return false;
    vector<int> outgoing(n+1,-1), pos(n+1,-1), order;
    for (int i=0; i<=n; ++i) {
        int u = terms[i].minus;
        if (outgoing[u] >= 0) return false;
        outgoing[u] = i;
    }
    int u = 0;
    for (int i=0; i<=n; ++i) {
        if (pos[u] >= 0) return false;
        pos[u] = i;
        order.push_back(outgoing[u]);
        u = terms[outgoing[u]].plus;
    }
    if (u) return false;
    for (int i=1; i<=n; ++i) {
        int p = v[i].prev;
        if (p && v[p].lo < v[i].hi && abs(pos[i]-pos[p]) != 1) return false;
    }
    map<int,int> changes;
    map<int,long long> total;
    auto change = [&](int at,int value) {
        if (value && !(changes[at] += value)) changes.erase(at);
    };
    long long units=0, minimum=0, offset=0;
    auto trim = [&](long long count, bool low) {
        units -= count;
        while (count) {
            auto left = low ? changes.begin() : prev(changes.end(),2);
            auto right = next(left);
            int a=left->first, b=right->first;
            int copies = low ? left->second : -right->second;
            long long take = min(count, (long long)(b-a)*copies);
            count -= take;
            int levels = int(take/copies), tail = int(take%copies);
            if (low) {
                if (levels) { total[a+levels] += copies; total[a] -= copies; }
                total[a+levels] += tail;
                changes.erase(left);
                change(a+levels,copies-tail); change(a+levels+1,tail);
            } else {
                changes.erase(right);
                change(b-levels,-copies+tail); change(b-levels-1,-tail);
            }
        }
    };
    for (int idx : order) {
        Term e = terms[idx];
        int a=e.minus, b=e.plus;
        int lo=int(max(0LL,(long long)e.base+v[b].lo-v[a].hi));
        int hi=int(min(2000000000LL,(long long)e.base+v[b].hi-v[a].lo));
        if (a && b && v[a].prev==b) lo=max(lo,e.base);
        if (a && b && v[b].prev==a) hi=min(hi,e.base);
        if (lo>hi) return false;
        change(lo,1); change(hi,-1); units += hi-lo;
        ++total[lo]; minimum += lo; offset += e.base;
        long long lower=offset+v[b].lo, upper=offset+v[b].hi;
        if (lower > minimum+units || upper < minimum) return false;
        if (lower>minimum) { trim(lower-minimum,true); minimum=lower; }
        if (minimum+units>upper) trim(minimum+units-upper,false);
    }
    // Each fully consumed run is copies*(2^end - 2^start). Normalize the
    // signed coefficients once; the final sum has at most terms.size() bits.
    int exponent=0;
    long long carry=0;
    auto digit = [&]() {
        int bit = int(carry & 1LL);
        if (bit) answer.push_back(exponent);
        carry = (carry-bit)/2; ++exponent;
    };
    for (auto [at,coefficient] : total) {
        while (carry && exponent<at) digit();
        exponent=at; carry+=coefficient;
    }
    while (carry) digit();
    return true;
}

// Place long connected graphs near their balanced scores before the exact
// convex descent. A cap z on every exponent gives difference constraints.
// Shortest paths give the two attainable envelopes. Tight vertices anchor
// the next pass; the exact optimizer below may still move every vertex.
void balanceStart(const vector<Bounds> &var,const vector<Term> &terms,vector<int> &x) {
    using I=long long;
    constexpr I scale=4096, big=I(1)<<60;
    int n=int(x.size())-1;
    vector<char> pinned(n+1);
    pinned[0]=true;
    struct Arc { int to; I base; bool priced; };
    using Item=pair<I,int>;
    for (int pass=0;pass<192;++pass) {
        vector<vector<Arc>> forward(n+1),reverse(n+1);
        auto add=[&](int u,int v,I base,bool priced) {
            forward[u].push_back({v,base,priced});
            reverse[v].push_back({u,base,priced});
        };
        vector<I> lower(n+1),upper(n+1),tightLo(n+1,-big),tightHi(n+1,big);
        I floor=0,ceil=0;
        for (int i=1;i<=n;++i) {
            lower[i]=scale*(pinned[i]?x[i]:var[i].lo);
            upper[i]=scale*(pinned[i]?x[i]:var[i].hi);
            if (var[i].prev) add(var[i].prev,i,0,false);
        }
        for (Term e:terms) {
            int a=e.minus,b=e.plus;
            if (pinned[a] && pinned[b]) continue;
            ceil=max(ceil,scale*exponentAt(e,x));
            if (pinned[a]) tightHi[b]=min(tightHi[b],scale*(I(x[a])-e.base));
            else if (pinned[b]) tightLo[a]=max(tightLo[a],scale*(I(x[b])+e.base));
            else {
                I base=scale*e.base;
                add(a,b,base,true);
                floor=max(floor,base);
            }
        }
        vector<I> bound(n+1),opposite(n+1);
        auto envelope=[&](I z,bool backwards) {
            const auto &graph=backwards ? reverse : forward;
            vector<Item> initial;
            initial.reserve(n);
            for (int i=1;i<=n;++i) {
                I lo=max(lower[i],tightLo[i]-z),hi=min(upper[i],tightHi[i]+z);
                if (lo>hi) return false;
                bound[i]=backwards ? -lo : hi;
                opposite[i]=backwards ? -hi : lo;
            }
            // Only vertices with a relaxable outgoing edge need to be sources.
            for (int i=1;i<=n;++i) for (auto e:graph[i])
                if (bound[i]+(e.priced?z-e.base:0)<bound[e.to]) {
                    initial.emplace_back(bound[i],i); break;
                }
            priority_queue<Item,vector<Item>,greater<Item>> queue(greater<Item>{},std::move(initial));
            while (!queue.empty()) {
                auto [d,i]=queue.top(); queue.pop();
                if (d!=bound[i]) continue;
                for (auto e:graph[i]) {
                    I value=d+(e.priced?z-e.base:0);
                    if (value<opposite[e.to]) return false;
                    if (value<bound[e.to]) { bound[e.to]=value; queue.emplace(value,e.to); }
                }
            }
            return true;
        };
        I left=floor-1,right=max(floor,ceil);
        while (left+1<right) {
            I mid=left+(right-left)/2;
            if (envelope(mid,false)) right=mid; else left=mid;
        }
        if (!envelope(right,false)) break;
        vector<I> top=bound;
        if (!envelope(right,true)) break;
        int count=0,remain=0;
        for (int i=1;i<=n;++i) if (!pinned[i]) {
            x[i]=int((top[i]-bound[i])/(2*scale));
            if (top[i]+bound[i]<=2*scale) { pinned[i]=true; ++count; }
            else ++remain;
        }
        if (remain && n>=20) {
            // Once the score ranges on two sides of an order constraint are
            // disjoint, it cannot couple their warm starts. Solve independent
            // free regions at their own exponent scales.
            DSU regions(n+1);
            vector<Bounds> box=var;
            for (int i=1;i<=n;++i) {
                box[i].lo=max(box[i].lo,int(-bound[i]/scale));
                box[i].hi=min(box[i].hi,int((top[i]+scale-1)/scale));
                if (pinned[i]) box[i].lo=box[i].hi=x[i];
            }
            for (int i=1;i<=n;++i) if (int p=box[i].prev) box[i].hi=min(box[i].hi,box[p].hi);
            for (int i=n;i;--i) if (int p=box[i].prev) box[p].lo=max(box[p].lo,box[i].lo);
            for (auto e:terms) if (!pinned[e.plus] && !pinned[e.minus]) regions.join(e.plus,e.minus);
            for (int i=1;i<=n;++i) {
                int p=box[i].prev;
                if (p && !pinned[i] && !pinned[p] && box[p].lo<box[i].hi) regions.join(p,i);
                else box[i].prev=0;
            }
            vector<int> size(n+1),group(n+1,-1),local(n+1);
            int largest=0;
            for (int i=1;i<=n;++i) if (!pinned[i]) largest=max(largest,++size[regions.find(i)]);
            if (largest*5<=n*4) {
                struct Region {
                    vector<Bounds> v{{0,0,0}};
                    vector<int> ids{0},value{0};
                    vector<Term> e;
                };
                vector<Region> parts;
                for (int i=1;i<=n;++i) if (!pinned[i]) {
                    int r=regions.find(i);
                    if (group[r]<0) { group[r]=int(parts.size()); parts.emplace_back(); }
                    auto &part=parts[group[r]];
                    local[i]=int(part.v.size());
                    part.v.push_back({box[i].lo,box[i].hi,local[box[i].prev]});
                    part.ids.push_back(i); part.value.push_back(x[i]);
                }
                for (Term e:terms) {
                    if (pinned[e.plus] && pinned[e.minus]) continue;
                    int r=regions.find(pinned[e.plus]?e.minus:e.plus);
                    if (pinned[e.plus]) { e.base+=x[e.plus]; e.plus=0; }
                    if (pinned[e.minus]) { e.base-=x[e.minus]; e.minus=0; }
                    parts[group[r]].e.push_back({local[e.plus],local[e.minus],e.base});
                }
                for (auto &part:parts) if (!part.e.empty()) {
                    balanceStart(part.v,part.e,part.value);
                    for (int i=1;i<int(part.v.size());++i) x[part.ids[i]]=part.value[i];
                }
                return;
            }
        }
        if (!count || !remain) break;
    }
}

// Polish the continuous starting point with simultaneous ordered updates.
// AM-GM majorizes 2^(db-da) by (2^(2db)+2^(-2da))/2. Each resulting
// one-dimensional ordered fit is solved by pooling adjacent violators.
void orderedFit(const vector<Bounds> &v,const vector<Term> &terms,vector<int> &x) {
    constexpr double empty=-1e30;
    auto add=[](double a,double b) {
        if (a<b) swap(a,b);
        return a-b>44 ? a : a+log2(1.0+exp2(b-a));
    };
    struct Block { int first,last,lo,hi; double a,b,fit; };
    auto fit=[&](const Block &b) {
        if (b.a==empty && b.b==empty) return double(b.lo);
        return clamp((b.b-b.a)*0.25,double(b.lo),double(b.hi));
    };
    int n=int(x.size())-1;
    vector<double> y(x.begin(),x.end()),a(n+1),b(n+1);
    vector<Block> blocks;
    blocks.reserve(n);
    for (int pass=0;pass<180;++pass) {
        fill(a.begin(),a.end(),empty); fill(b.begin(),b.end(),empty);
        for (auto e:terms) {
            double sum=y[e.plus]+y[e.minus];
            if (e.plus) a[e.plus]=add(a[e.plus],e.base-sum);
            if (e.minus) b[e.minus]=add(b[e.minus],e.base+sum);
        }
        blocks.clear();
        int start=0;
        for (int i=1;i<=n;++i) {
            if (!v[i].prev) start=int(blocks.size());
            Block z{i,i,v[i].lo,v[i].hi,a[i],b[i],0};
            z.fit=fit(z);
            while (int(blocks.size())>start && blocks.back().fit<z.fit) {
                Block left=blocks.back(); blocks.pop_back();
                z.first=left.first; z.lo=max(z.lo,left.lo); z.hi=min(z.hi,left.hi);
                z.a=add(z.a,left.a); z.b=add(z.b,left.b); z.fit=fit(z);
            }
            blocks.push_back(z);
        }
        double change=0;
        for (auto &z:blocks) for (int i=z.first;i<=z.last;++i) {
            change=max(change,abs(y[i]-z.fit)); y[i]=z.fit;
        }
        if (change<0.025) break;
    }
    for (int i=1;i<=n;++i) x[i]=int(y[i]+0.5);
}

// The objective is a sum of discrete convex functions of differences.
// On an ordered box, absence of an improving unit subset shift in both
// directions is the local-to-global optimality criterion for this objective.
void minimizeComponent(const vector<Bounds> &var, const vector<Term> &terms,
                       vector<int> &answer) {
    int n = int(var.size()) - 1;
    if (n >= 3 && minimizePath(var,terms,answer)) return;
    vector<int> x(n + 1), next(n + 1);
    vector<vector<int>> incident(n + 1);
    for (int i = 1; i <= n; ++i) {
        x[i] = var[i].lo + (var[i].hi - var[i].lo) / 2;
        if (var[i].prev) next[var[i].prev] = i;
    }
    if (n>=12) {
        balanceStart(var,terms,x);
        orderedFit(var,terms,x);
    }
    for (int k = 0; k < int(terms.size()); ++k) {
        if (terms[k].plus) incident[terms[k].plus].push_back(k);
        if (terms[k].minus) incident[terms[k].minus].push_back(k);
    }
    int leaves=int(bit_ceil(unsigned(n)));
    vector<vector<int>> crossing;
    if (n>=24) {
        crossing.resize(2*leaves);
        for (int k=0;k<int(terms.size());++k) {
            int a=terms[k].minus ? leaves+terms[k].minus-1 : 0;
            int b=terms[k].plus ? leaves+terms[k].plus-1 : 0;
            while (a!=b) {
                if (a) { if (a<leaves) crossing[a].push_back(k); a/=2; }
                if (b) { if (b<leaves) crossing[b].push_back(k); b/=2; }
            }
        }
    }
    auto intervalSweep=[&](bool reverse) {
        bool changed=false;
        for (int k=1;k<leaves;++k) {
            int node=reverse ? leaves-k : k;
            if (crossing[node].empty()) continue;
            int width=leaves/int(bit_floor(unsigned(node)));
            int l=(node*width-leaves)+1,r=min(n,l+width-1);
            int low=-LIMIT,high=LIMIT;
            for (int i=l;i<=r;++i) {
                low=max(low,var[i].lo-x[i]); high=min(high,var[i].hi-x[i]);
                if (next[i]>r) low=max(low,x[next[i]]-x[i]);
                if (var[i].prev && var[i].prev<l) high=min(high,x[var[i].prev]-x[i]);
            }
            if (!low && !high) continue;
            vector<int> a,b;
            for (int t:crossing[node]) {
                auto e=terms[t];
                (e.plus>=l && e.plus<=r ? a:b).push_back(exponentAt(e,x));
            }
            int d=bestShift(std::move(a),std::move(b),low,high);
            if (d) { changed=true; for (int i=l;i<=r;++i) x[i]+=d; }
        }
        return changed;
    };
    auto coordinate = [&](int i) {
        int lo = var[i].lo, hi = var[i].hi;
        if (next[i]) lo = max(lo, x[next[i]]);
        if (var[i].prev) hi = min(hi, x[var[i].prev]);
        if (lo == hi) { x[i] = lo; return false; }
        vector<int> a, b;
        for (int k : incident[i]) {
            const Term &e = terms[k];
            (e.plus == i ? a : b).push_back(exponentAt(e, x));
        }
        int d = bestShift(std::move(a), std::move(b), lo - x[i], hi - x[i]);
        x[i] += d;
        return d != 0;
    };
    auto subset = [&](int sign) {
        Cut cut(n);
        const int source = 0, sink = n + 1;
        for (int i = 1; i <= n; ++i) {
            if (sign > 0 ? x[i] == var[i].hi : x[i] == var[i].lo) cut.hard(i, sink);
            int j = var[i].prev;
            if (j && x[i] == x[j])
                cut.hard(sign > 0 ? i : j, sign > 0 ? j : i);
        }
        for (const Term &e : terms) {
            int p = sign > 0 ? e.plus : e.minus, m = sign > 0 ? e.minus : e.plus;
            int weight = exponentAt(e, x);
            if (m) cut.power(source, m, weight);
            if (p) {
                cut.power(p, sink, weight);
                cut.power(p, m ? m : sink, weight);
            }
        }
        const auto chosen = cut.solve();
        if (n>=24) {
            DSU groups(n+1);
            vector<int> peak(n+1,-1);
            for (const auto &e:terms) {
                int w=exponentAt(e,x);
                peak[e.plus]=max(peak[e.plus],w); peak[e.minus]=max(peak[e.minus],w);
            }
            for (const auto &e:terms) if (chosen[e.plus] && chosen[e.minus] &&
                exponentAt(e,x)+4>=max(peak[e.plus],peak[e.minus])) groups.join(e.plus,e.minus);
            for (int i=1;i<=n;++i) if (chosen[i] && chosen[var[i].prev] &&
                     x[i]==x[var[i].prev]) groups.join(i,var[i].prev);
            vector<vector<int>> parts(n+1);
            for (int i=1;i<=n;++i) if (chosen[i]) parts[groups.find(i)].push_back(i);
            bool moved=false;
            for (const auto &part:parts) if (!part.empty()) {
                vector<int> a,b;
                int limit=LIMIT;
                for (int i:part) {
                    limit=min(limit,sign>0 ? var[i].hi-x[i] : x[i]-var[i].lo);
                    int other=sign>0 ? var[i].prev : next[i];
                    if (other && groups.find(other)!=groups.find(i)) limit=min(limit,abs(x[i]-x[other]));
                    for (int k:incident[i]) {
                        Term e=terms[k];
                        if (groups.find(e.plus)==groups.find(e.minus)) continue;
                        ((sign>0)==(e.plus==i) ? a:b).push_back(exponentAt(e,x));
                    }
                }
                if (b.empty()) continue;
                int shift=bestShift(std::move(a),std::move(b),0,limit);
                if (shift) { moved=true; for (int i:part) x[i]+=sign*shift; }
            }
            if (moved) return true;
        }
        int limit = LIMIT;
        vector<int> a, b;
        for (int i = 1; i <= n; ++i) if (chosen[i]) {
            limit = min(limit, sign > 0 ? var[i].hi - x[i] : x[i] - var[i].lo);
            int j = sign > 0 ? var[i].prev : next[i];
            if (j && !chosen[j]) limit = min(limit, abs(x[i] - x[j]));
        }
        for (const Term &e : terms) if (chosen[e.plus] != chosen[e.minus]) {
            const bool rises = sign > 0 ? chosen[e.plus] : chosen[e.minus];
            (rises ? a : b).push_back(exponentAt(e, x));
        }
        if (b.empty()) return false;
        const int shift = bestShift(std::move(a), std::move(b), 0, limit);
        if (!shift) return false;
        for (int i = 1; i <= n; ++i) if (chosen[i]) x[i] += sign * shift;
        return true;
    };
    auto windowShift=[&](int l,int r,int sign) {
        int size=r-l+1,sink=size+1;
        Cut cut(size);
        auto local=[&](int i){ return i>=l && i<=r ? i-l+1 : 0; };
        vector<int> edges;
        for (int i=l;i<=r;++i) {
            int id=local(i),other=sign>0 ? var[i].prev : next[i];
            if (sign>0 ? x[i]==var[i].hi : x[i]==var[i].lo) cut.hard(id,sink);
            if (other && x[other]==x[i]) cut.hard(id,local(other)?local(other):sink);
            for (int t:incident[i]) {
                Term e=terms[t];
                if (e.plus!=i && local(e.plus)) continue;
                edges.push_back(t);
                int p=local(sign>0?e.plus:e.minus),m=local(sign>0?e.minus:e.plus);
                int w=exponentAt(e,x);
                if (m) cut.power(0,m,w);
                if (p) { cut.power(p,sink,w); cut.power(p,m?m:sink,w); }
            }
        }
        auto chosen=cut.solve();
        int limit=LIMIT;
        for (int i=l;i<=r;++i) if (chosen[local(i)]) {
            limit=min(limit,sign>0 ? var[i].hi-x[i] : x[i]-var[i].lo);
            int j=sign>0 ? var[i].prev : next[i];
            if (j && !chosen[local(j)]) limit=min(limit,abs(x[j]-x[i]));
        }
        vector<int> a,b;
        for (int t:edges) {
            Term e=terms[t];
            if (chosen[local(e.plus)]==chosen[local(e.minus)]) continue;
            ((sign>0)==bool(chosen[local(e.plus)]) ? a:b).push_back(exponentAt(e,x));
        }
        if (b.empty()) return false;
        int shift=bestShift(std::move(a),std::move(b),0,limit);
        if (shift) for (int i=l;i<=r;++i) if (chosen[local(i)]) x[i]+=sign*shift;
        return shift!=0;
    };
    if (n == 1) coordinate(1);
    else {
        int iteration=0;
        for (;;) {
            for (int pass = 0; pass < 6; ++pass) {
                bool changed = false;
                if (!crossing.empty() && pass<2) changed=intervalSweep(pass&1);
                for (int j = 1; j <= n; ++j)
                    changed |= coordinate(pass & 1 ? n + 1 - j : j);
                if (!changed) break;
            }
            if (n>=96) {
                bool improved=false;
                int width=(iteration%4<2) ? 32 : 96;
                for (int l=1-(iteration%2)*width/2;l<=n;l+=width) {
                    int a=max(l,1),b=min(n,l+width-1);
                    improved|=windowShift(a,b,1);
                    improved|=windowShift(a,b,-1);
                }
                if (++iteration%8 && improved) continue;
            }
            if (!subset(1) && !subset(-1)) break;
        }
    }
    for (const auto &e : terms) answer.push_back(exponentAt(e, x));
}

vector<int> optimize(vector<Bounds> var, vector<Term> terms) {
    vector<int> answer;
    answer.reserve(terms.size());
    for (;;) {
        const int n = int(var.size()) - 1;
        vector<int> plus(n + 1), minus(n + 1), next(n + 1);
        size_t kept = 0;
        for (auto e : terms) {
            if (var[e.plus].lo == var[e.plus].hi) {
                e.base += var[e.plus].lo;
                e.plus = 0;
            }
            if (var[e.minus].lo == var[e.minus].hi) {
                e.base -= var[e.minus].lo;
                e.minus = 0;
            }
            if (e.plus == e.minus) answer.push_back(e.base);
            else {
                ++plus[e.plus]; ++minus[e.minus];
                terms[kept++] = e;
            }
        }
        terms.resize(kept);
        if (terms.empty()) return answer;
        for (int i = 1; i <= n; ++i) if (var[i].prev) next[var[i].prev] = i;
        DSU sets(n + 1);
        bool changed = false;
        for (int i = 1; i <= n; ++i) {
            if (var[i].lo == var[i].hi) continue;
            int j = next[i], p = var[i].prev;
            if (!minus[i] && (!j || var[j].hi <= var[i].lo)) {
                var[i].hi = var[i].lo; changed = true;
            } else if (!plus[i] && (!p || var[p].lo >= var[i].hi)) {
                var[i].lo = var[i].hi; changed = true;
            } else if (!minus[i] && j && var[j].lo >= var[i].lo) {
                sets.join(i, j); changed = true;
            } else if (!plus[i] && p && var[p].hi <= var[i].hi) {
                sets.join(i, p); changed = true;
            }
        }
        if (!changed) break;
        vector<int> id(n + 1);
        vector<Bounds> nv(1, {0, 0, 0});
        for (int i = 1; i <= n; ++i) {
            int r = sets.find(i);
            if (!id[r]) { id[r] = int(nv.size()); nv.push_back({0, LIMIT + 10001, 0}); }
            int k = id[i] = id[r];
            nv[k].lo = max(nv[k].lo, var[i].lo);
            nv[k].hi = min(nv[k].hi, var[i].hi);
            int p = var[i].prev;
            if (p && id[p] != k) nv[k].prev = id[p];
        }
        for (auto &e : terms) { e.plus = id[e.plus]; e.minus = id[e.minus]; }
        var.swap(nv);
    }
    int n = int(var.size()) - 1;
    DSU sets(n + 1);
    for (int i = 1; i <= n; ++i) if (var[i].prev && var[i].lo != var[i].hi &&
            var[var[i].prev].lo != var[var[i].prev].hi) sets.join(i, var[i].prev);
    for (auto e : terms) if (e.plus && e.minus) sets.join(e.plus, e.minus);
    struct Part { vector<Bounds> var{{0, 0, 0}}; vector<Term> terms; };
    vector<Part> parts;
    vector<int> group(n + 1, -1), local(n + 1);
    for (int i = 1; i <= n; ++i) if (var[i].lo != var[i].hi) {
        int r = sets.find(i);
        if (group[r] < 0) { group[r] = int(parts.size()); parts.emplace_back(); }
        group[i] = group[r];
        auto &v = parts[group[i]].var;
        local[i] = int(v.size());
        v.push_back({var[i].lo, var[i].hi, local[var[i].prev]});
    }
    for (auto e : terms)
        parts[group[e.plus ? e.plus : e.minus]].terms.push_back(
            {local[e.plus], local[e.minus], e.base});
    for (auto &p : parts) if (!p.terms.empty()) minimizeComponent(p.var, p.terms, answer);
    return answer;
}

class Fenwick {
    int n;
    vector<int> tree;
public:
    explicit Fenwick(int size) : n(size), tree(size + 1) {
        for (int i = 1; i <= n; ++i) tree[i] = i & -i;
    }
    void add(int i, int delta) {
        for (; i <= n; i += i & -i) tree[i] += delta;
    }
    int kth(int k) const {
        int i = 0;
        for (int bit = int(bit_floor(unsigned(n))); bit; bit >>= 1) {
            if (i + bit <= n && tree[i + bit] < k) { i += bit; k -= tree[i]; }
        }
        return i + 1;
    }
};

// Historical records use negative rank IDs; new records use chronological IDs.
struct Instance {
    int n, M, T = 0;
    vector<int> target, best;
    vector<Record> hist;
    int timeOf(int id) const { return id > 0 ? T + id : hist[-id].time; }
    int before(int score) const {
        return int(partition_point(hist.begin() + 1, hist.end(),
            [score](const Record &r){ return r.score >= score; }) - hist.begin()) - 1;
    }
};

int fixedForm(const Instance &g, Input &in) {
    int L = in.integer(), N = g.M + L;
    if (!L) return 0;
    vector<int> at(N + 1), owner(L + 1), position(L + 1), best(g.n + 1);
    Fenwick alive(N);
    for (int j = 1; j <= L; ++j) {
        owner[j] = in.integer(); position[j] = in.integer();
        at[position[j]] = j;
        alive.add(position[j], -1);
    }
    vector<Bounds> var(1, {0, 0, 0});
    vector<int> id(L + 1), offset(L + 1);
    int h = 0, prev = 0, strict = 0;
    for (int p = 1; p <= N; ++p) {
        int j = at[p];
        if (!j) {
            at[p] = -(++h);
            int u = g.hist[h].owner;
            if (!best[u]) best[u] = p;
            prev = 0; strict = 0;
        } else {
            strict += prev > j;
            id[j] = int(var.size());
            offset[j] = -strict;
            var.push_back({(h < g.M ? g.hist[h+1].score + 1 : 1) + strict,
                           (h ? g.hist[h].score : LIMIT) + strict, id[prev]});
            prev = j;
        }
    }
    for (int i = 1; i < int(var.size()); ++i)
        if (var[i].prev) var[i].hi = min(var[i].hi, var[var[i].prev].hi);
    for (int i = int(var.size()) - 1; i; --i)
        if (var[i].prev) var[var[i].prev].lo = max(var[var[i].prev].lo, var[i].lo);
    vector<Term> terms;
    terms.reserve(L);
    for (int j = 1; j <= L; ++j) {
        int u = owner[j], a = at[best[u]], b = at[alive.kth(g.target[u])];
        int d = abs(g.timeOf(a) - g.timeOf(b));
        int sb = b < 0 ? g.hist[-b].score : offset[b];
        int sa = a < 0 ? g.hist[-a].score : offset[a];
        terms.push_back({b > 0 ? id[b] : 0, a > 0 ? id[a] : 0, d + sb - sa});
        best[u] = min(best[u], position[j]);
        alive.add(position[j], 1);
    }
    int result = 0;
    for (int e : optimize(std::move(var), std::move(terms)))
        result = (result + powmod(e)) % MOD;
    return result;
}

constexpr int K = 10;

// At most ten payments in the general case. Store the set bits of their sum
// so comparison never loses a low-order payment beside a very large one.
struct SmallSum {
    int size = 0;
    array<int, K + 1> bit{};
    void add(int e) {
        int i = size;
        while (i && bit[i-1] <= e) {
            if (bit[i-1] == e) {
                for (int j = i; j < size; ++j) bit[j-1] = bit[j];
                --size; ++e;
            }
            --i;
        }
        for (int j = size; j > i; --j) bit[j] = bit[j-1];
        bit[i] = e; ++size;
    }
    bool operator<(const SmallSum &v) const {
        return lexicographical_compare(bit.begin(), bit.begin() + size,
                                       v.bit.begin(), v.bit.begin() + v.size);
    }
    int highestAffordable(const SmallSum &other) const {
        int i = 0;
        while (i < other.size && i < size && bit[i] == other.bit[i]) ++i;
        for (int e = bit[i]; e >= 0; --e) {
            SmallSum total = other;
            total.add(e);
            if (total < *this) return e;
        }
        return -1;
    }
    // ceil((this-other)/2^offset)-1. The caller chooses offset so the
    // difference fits in 32 bits; equal high bits cancel modulo 2^48.
    long long scaledRoom(const SmallSum &other, int offset) const {
        auto high = [&](const SmallSum &x, int &i) {
            uint64_t val = 0;
            for (i=0; i<x.size && x.bit[i]>=offset; ++i) {
                int shift=x.bit[i]-offset;
                if (shift<48) val |= uint64_t(1)<<shift;
            }
            return val;
        };
        int i,j;
        uint64_t a=high(*this,i), b=high(other,j);
        bool extra=lexicographical_compare(other.bit.begin()+j,other.bit.begin()+other.size,
                                           bit.begin()+i,bit.begin()+size);
        return (long long)((a-b+extra)&((uint64_t(1)<<48)-1))-1;
    }
    int modulo() const {
        int total = 0;
        for (int i = 0; i < size; ++i) total = (total + powmod(bit[i])) % MOD;
        return total;
    }
};

struct Shape {
    int d = 0;
    array<int, K + 1> order{}, owner{}, lo{}, hi{}, deadline{}, cap{};
    array<int, K + 1> a{}, b{};
    array<bool, K + 1> hidden{};
};

class General {
    const Instance &g;
    int horizon, firstDeadline;
    vector<int> previousDeadline;
    SmallSum best;
    struct View {
        int d = 0;
        array<int, K + 1> id{}, rank{}, position{}, strict{};
        int at(int r) const {
            int i = 0;
            while (i < d && rank[i] < r) ++i;
            return i < d && rank[i] == r ? id[i] : -(r - i);
        }
    };
    struct Player {
        int u, a, b, rank;
        bool owed = false;
        int floor = 1;
        array<int,K+1> prior{};
    };
    array<int, 4096> scoreKey{}, scoreRank{};
    struct Memo { vector<int> key; SmallSum cost; };
    vector<Memo> memo;
    unsigned visits = 0;
    struct BeamNode { Shape shape; vector<int> active; SmallSum merit; uint32_t tie; };
    array<vector<BeamNode>,K+1> beam;
    int beamDepth = 0;
    unsigned calls = 0;
    clock_t stopAt = 0;
    bool stopped = false, requireCandidate = false;
    vector<int> bestOrder, guide;
    array<bool,K+1> guideFinal{};
    int guideTail=0;
    array<int,K+1> bestPrices{};
    static bool betterNode(const BeamNode &a, const BeamNode &b) {
        if (a.merit < b.merit) return true;
        if (b.merit < a.merit) return false;
        return a.tie < b.tie;
    }

    int before(int x) {
        unsigned slot = (uint32_t(x) * 2654435761u) >> 20;
        if (scoreKey[slot] != x) {
            scoreKey[slot] = x;
            scoreRank[slot] = g.before(x);
        }
        return scoreRank[slot];
    }
    bool view(Shape &s, View &v) {
        v.d = s.d;
        int above = LIMIT, offset = 0;
        for (int k = 0; k < s.d; ++k) {
            int j = s.order[k], strict = k && s.order[k-1] > j;
            s.hi[j] = min({s.hi[j], above - strict, s.cap[k+1]});
            above = s.hi[j];
            if (s.deadline[j]) {
                int h = s.deadline[j] - k;
                if (h <= 0) return false;
                s.lo[j] = max(s.lo[j], g.hist[h].score + 1);
            }
            v.id[k] = j; v.position[j] = k;
            v.strict[j] = offset += strict;
            if (s.lo[j] > above) return false;
            v.rank[k] = before(above) + k + 1;
        }
        for (int k = s.d - 2; k >= 0; --k) {
            int j = s.order[k], lower = s.order[k+1];
            s.lo[j] = max(s.lo[j], s.lo[lower] + (j > lower));
            if (s.lo[j] > s.hi[j]) return false;
        }
        return true;
    }
    Player inspect(const Shape &s, const View &v, int u) const {
        // A past final with deadline <= R is already in the first R. It must
        // precede the fee endpoint of anyone still needing a final at R: that
        // future record would otherwise permanently dislodge it. Delete these
        // finals from this owner's view and subtract their count from R.
        View filtered;
        int rTarget = g.target[u];
        for (int k = 0; k < s.d; ++k) {
            int j = v.id[k];
            if (s.deadline[j] && s.deadline[j] <= rTarget) continue;
            filtered.id[filtered.d] = j;
            filtered.rank[filtered.d] = v.rank[k] - k + filtered.d;
            ++filtered.d;
        }
        int omitted = s.d - filtered.d;
        int h = g.best[u], r = h, a = -h;
        for (int k = 0; k < filtered.d && filtered.rank[k] <= r; ++k) {
            int j = filtered.id[k];
            if (s.owner[j] == u) { a = j; r = filtered.rank[k]; break; }
            ++r;
        }
        Player p{u,a,0,r+omitted};
        for (int k = 0; k <= horizon-s.d && rTarget-k > omitted; ++k)
            p.prior[k] = filtered.at(rTarget-k-omitted);
        p.b = p.prior[0];
        return p;
    }
    void freeze(Shape &s, int u, int a) const {
        if (a > 0) s.deadline[a] = g.target[u];
        else {
            int k = g.target[u] + a + 1;
            if (k <= horizon) s.cap[k] = min(s.cap[k], g.hist[-a].score);
        }
    }
    int minimumExponent(const Shape &s, const View &v, int b, int a) const {
        int scoreB = b < 0 ? g.hist[-b].score : s.lo[b];
        int scoreA = a < 0 ? g.hist[-a].score : s.hi[a];
        int separation = a > 0 && b > 0 ? v.strict[a] - v.strict[b] : int(b > 0 && a < 0);
        return abs(g.timeOf(a) - g.timeOf(b)) + max(scoreB - scoreA, separation);
    }
    int nextLower(const Shape &s, const View &v, const Player &p, bool forced,
                  int newFloor = 1) const {
        int result = p.rank > g.target[p.u] ? minimumExponent(s, v, p.b, p.a) : 2050000000;
        if (forced || horizon - s.d <= 1) return result;
        int r = g.target[p.u];
        int from = max(1, r - (horizon - s.d - 1));
        if (p.b > 0 && s.deadline[p.b] && s.deadline[p.b] <= r) result = 2050000000;
        for (int k = r - 1; k >= from; --k) {
            if (k >= p.rank) continue;
            int b = p.prior[r-k];
            if (!b) break;
            if (b > 0 && s.deadline[b] && s.deadline[b] <= r) continue;
            result = min(result, minimumExponent(s, v, b, p.a));
        }
        int scoreB = p.b < 0 ? g.hist[-p.b].score : s.lo[p.b];
        if (scoreB < LIMIT && newFloor <= LIMIT) {
            int scoreA = p.a < 0 ? g.hist[-p.a].score : s.hi[p.a];
            int gap = max(max(scoreB + 1, newFloor) - scoreA, int(p.a < 0));
            result = min(result, g.T + s.d + 1 - g.timeOf(p.a) + gap);
        }
        return result;
    }
    void recordBest(const Shape &s,const View &v,const SmallSum &value) {
        best=value;
        bestOrder.assign(s.owner.begin()+1,s.owner.begin()+1+s.d);
        for (int j=1;j<=s.d;++j) bestPrices[j]=minimumExponent(s,v,s.b[j],s.a[j]);
    }
    void complete(const Shape &s, const View &v, const SmallSum &lower) {
        if (!(lower < best)) return;
        bool attained = true;
        for (int j = 1; j <= s.d; ++j) {
            int a = s.a[j], b = s.b[j];
            int ma = a < 0 ? g.hist[-a].score : s.hi[a];
            int mb = b < 0 ? g.hist[-b].score : s.hi[b];
            if (mb-ma + abs(g.timeOf(a)-g.timeOf(b)) != minimumExponent(s,v,b,a)) {
                attained = false; break;
            }
        }
        if (attained) { recordBest(s,v,lower); return; }
        vector<Bounds> vars(1, {0, 0, 0});
        vector<Term> terms;
        for (int k = 0; k < s.d; ++k) {
            int j = s.order[k], offset = v.strict[j];
            // All new scores form one ordered chain after adding the strict offsets.
            vars.push_back({s.lo[j] + offset, s.hi[j] + offset, k});
        }
        for (int j = 1; j <= s.d; ++j) {
            int a = s.a[j], b = s.b[j];
            int mb = b < 0 ? g.hist[-b].score : -v.strict[b];
            int ma = a < 0 ? g.hist[-a].score : -v.strict[a];
            terms.push_back({b > 0 ? v.position[b]+1 : 0, a > 0 ? v.position[a]+1 : 0,
                             abs(g.timeOf(a) - g.timeOf(b)) + mb - ma});
        }
        SmallSum candidate;
        for (int e : optimize(std::move(vars), std::move(terms))) candidate.add(e);
        if (candidate < best) recordBest(s,v,candidate);
    }

    // For a deadline r, all count(r) compulsory final records are in the
    // first r slots. At most r-count(r) historical or extraneous records can
    // precede any one of them. Apply this to every prefix of the deadlines.
    bool finalBounds(Shape &s, vector<Player> &need) {
        array<int, K * 2> due{};
        int count = 0;
        for (int j = 1; j <= s.d; ++j) if (s.deadline[j]) due[count++] = s.deadline[j];
        for (auto &p : need) due[count++] = g.target[p.u];
        sort(due.begin(), due.begin() + count);
        for (int i = 0; i < count; ++i) {
            if (i+1 < count && due[i+1] == due[i]) continue;
            const int r = due[i], room = r - (i + 1);
            if (room < 0) return false;
            const int floor = g.hist[room+1].score + 1;
            if (floor > LIMIT) return false;
            for (auto &p : need) if (g.target[p.u] <= r) p.floor = max(p.floor, floor);
            int outside = 0;
            for (int k = 0; k < s.d; ++k) {
                int j = s.order[k];
                if (!s.deadline[j] || s.deadline[j] > r) { ++outside; continue; }
                if (outside > room) return false;
                s.lo[j] = max(s.lo[j], g.hist[room-outside+1].score + 1);
                if (s.lo[j] > s.hi[j]) return false;
            }
        }
        return true;
    }
    // When every remaining move is compulsory and has the same deadline r,
    // all of its records must beat the current (r-left+1)-th record. Hence
    // the j-th fee uses the current (r-j+1)-th record, independent of order.
    bool equalDeadline(Shape s, const View &v, const vector<Player> &missed) {
        int h = int(missed.size()), r = g.target[missed[0].u];
        if (h < 2 || r < h) return false;
        for (auto &p : missed) if (g.target[p.u] != r) return false;
        auto fixed = [&](int id){ return id < 0 || s.lo[id] == s.hi[id]; };
        for (int k = 0; k < h; ++k)
            if (!missed[0].prior[k] || !fixed(missed[0].prior[k]) || !fixed(missed[k].a)) return false;
        int anchor = missed[0].prior[h-1];
        int q = (anchor < 0 ? g.hist[-anchor].score : s.lo[anchor]) + 1;
        if (q > LIMIT) return true;
        array<array<int,K>,K> costs{};
        for (int k = 0; k < h; ++k) for (int i = 0; i < h; ++i)
            costs[k][i] = minimumExponent(s,v,missed[i].prior[k],missed[i].a);
        vector<SmallSum> dp(1 << h);
        vector<char> valid(1 << h);
        valid[0] = true;
        vector<int> pred(1 << h);
        for (int mask = 1; mask < (1 << h); ++mask) {
            int k = popcount(unsigned(mask))-1;
            for (int m = mask; m; m &= m-1) {
                int i = countr_zero(unsigned(m));
                if (missed[i].rank <= r-k || !valid[mask ^ (1<<i)]) continue;
                SmallSum x = dp[mask ^ (1<<i)];
                x.add(costs[k][i]);
                if (!valid[mask] || x < dp[mask]) { dp[mask] = x; pred[mask] = i; }
                valid[mask] = true;
            }
        }
        if (!valid.back()) return true;
        for (int k = 0; k <= s.d; ++k) {
            Shape finish = s;
            for (int p = s.d-1; p >= k; --p) finish.order[p+h] = s.order[p];
            for (int p = h-1, mask = (1<<h)-1; p >= 0; --p) {
                int id = s.d+p+1, i = pred[mask];
                finish.order[k+p] = id;
                finish.lo[id] = finish.hi[id] = q; finish.deadline[id] = r;
                finish.owner[id] = missed[i].u;
                finish.a[id] = missed[i].a; finish.b[id] = missed[i].prior[p];
                mask ^= 1 << i;
            }
            finish.d += h;
            View result;
            if (view(finish, result)) {
                SmallSum lower = dp.back();
                for (int j = 1; j <= s.d; ++j) lower.add(minimumExponent(finish,result,s.b[j],s.a[j]));
                complete(finish, result, lower);
            }
        }
        return true;
    }
    // Cache the conditional objective, including all variable terms. A smaller
    // constant dominates the same remaining board for every score assignment.
    bool dominated(const Shape &s, const vector<int> &active) {
        if (++visits < 1500 || s.d < 2 || horizon-s.d < 2) return false;
        if (memo.empty()) memo.resize(8192);
        vector<int> key;
        key.reserve(10*s.d + active.size() + horizon + 4);
        key.push_back(horizon); key.push_back(s.d);
        int prev = 0;
        for (int k = 0; k < s.d; ++k) {
            int j = s.order[k];
            bool anonymous = s.deadline[j] == firstDeadline && s.lo[j] == LIMIT;
            key.push_back(anonymous ? 0 : j);
            key.push_back(anonymous ? 0 : s.owner[j]);
            key.push_back(s.lo[j]); key.push_back(s.hi[j]);
            key.push_back(s.deadline[j]); key.push_back(prev > j);
            key.push_back(s.hidden[j]);
            prev = j;
        }
        key.insert(key.end(),s.cap.begin()+1,s.cap.begin()+1+horizon);
        key.push_back(int(active.size()));
        auto start = key.size();
        key.insert(key.end(),active.begin(),active.end());
        sort(key.begin()+start,key.end());
        array<pair<int,int>,K> variable{};
        int count = 0;
        SmallSum constant;
        for (int j = 1; j <= s.d; ++j) {
            int a = s.a[j], b = s.b[j], d = abs(g.timeOf(a)-g.timeOf(b));
            if (b < 0) { d += g.hist[-b].score; b = 0; }
            else if (s.lo[b] == s.hi[b]) { d += s.lo[b]; b = 0; }
            if (a < 0) { d -= g.hist[-a].score; a = 0; }
            else if (s.lo[a] == s.hi[a]) { d -= s.lo[a]; a = 0; }
            if (a || b) variable[count++] = {b*16+a,d};
            else constant.add(d);
        }
        sort(variable.begin(),variable.begin()+count);
        for (int i = 0; i < count; ++i) {
            key.push_back(variable[i].first); key.push_back(variable[i].second);
        }
        uint32_t hash = 1234567;
        for (int x : key) hash = (hash ^ uint32_t(x)) * 16777619u;
        auto &slot = memo[(hash ^ (hash >> 16)) & (memo.size()-1)];
        if (slot.key == key && !(constant < slot.cost)) return true;
        slot.key = std::move(key); slot.cost = constant;
        return false;
    }
    bool affordableSlots(const Shape &s, const View &v, const vector<Player> &need,
                         const array<int,K> &bounds, const SmallSum &lower) const {
        const int rows=int(need.size()), cols=horizon-s.d;
        if (rows<2 || cols<3 || best.bit[0]==2100000000) return true;
        const int extra=cols-rows, highest=best.highestAffordable(lower);
        const int scale=max(0,highest-28);
        const long long room=best.scaledRoom(lower,scale), inf=room+1;
        long long cost[K+1][K+1]{};
        for (int i=0;i<rows;++i) {
            const auto &p=need[i];
            const int r=g.target[p.u], t=g.timeOf(p.a);
            int flexible=extra, floor=extra ? 1 : LIMIT+1;
            for (auto &w:need) if (g.target[w.u]>r) {
                ++flexible; floor=min(floor,w.floor);
            }
            bool possible=false;
            for (int k=0;k<cols;++k) {
                int first=max(0,k-flexible), e=2050000000;
                if (p.rank+k>r && p.prior[first]) {
                    for (int h=first;h<=k && p.prior[h];++h)
                        if (r-h<p.rank)
                            e=min(e,minimumExponent(s,v,p.prior[h],p.a));
                    if (k>first && floor<=LIMIT) {
                        int b=p.prior[first];
                        int sb=b<0 ? g.hist[-b].score : s.lo[b];
                        int sa=p.a<0 ? g.hist[-p.a].score : s.hi[p.a];
                        if (sb<LIMIT) e=min(e,g.T+s.d+1-t+
                                      max(max(sb+1,floor)-sa,int(p.a<0)));
                    }
                }
                int lb=bounds[s.d+i];
                long long penalty=0;
                if (e>lb && e>=scale) {
                    if (e-scale>31) penalty=inf;
                    else penalty=min(inf,(1LL<<(e-scale))-(1LL<<max(0,lb-scale)));
                }
                cost[i+1][k+1]=penalty;
                possible |= penalty<=room;
            }
            if (!possible) return false;
        }
        // Distinct first payments occupy distinct chronological slots. Integer
        // costs are rounded down, giving a valid bound even for giant powers.
        long long u[K+1]{}, w[K+1]{};
        int match[K+1]{}, via[K+1]{};
        for (int i=1;i<=rows;++i) {
            match[0]=i;
            long long dist[K+1];
            fill(dist+1,dist+cols+1,1LL<<55);
            bool used[K+1]{};
            int j=0;
            do {
                used[j]=true;
                int a=match[j], next=0;
                long long step=1LL<<55;
                for (int k=1;k<=cols;++k) if (!used[k]) {
                    long long d=cost[a][k]-u[a]-w[k];
                    if (d<dist[k]) { dist[k]=d; via[k]=j; }
                    if (dist[k]<step) { step=dist[k]; next=k; }
                }
                for (int k=0;k<=cols;++k) {
                    if (used[k]) { u[match[k]]+=step; w[k]-=step; }
                    else dist[k]-=step;
                }
                j=next;
            } while (match[j]);
            do { int k=via[j]; match[j]=match[k]; j=k; } while (j);
            if (-w[0]>room) return false;
        }
        return true;
    }
    bool pairedBound(const Shape &s, const View &v, const vector<Player> &need,
                     const array<int,K> &bounds, int nb, size_t numMissed) const {
        if (nb<2 || best.bit[0]==2100000000) return true;
        array<Term,K> es{};
        auto term = [&](int b,int a) {
            int dt=abs(g.timeOf(a)-g.timeOf(b));
            if (b<0) { dt+=g.hist[-b].score; b=0; }
            if (a<0) { dt-=g.hist[-a].score; a=0; }
            return Term{b,a,dt};
        };
        for (int j=1;j<=s.d;++j) es[j-1]=term(s.b[j],s.a[j]);
        for (int i=0;i<int(need.size());++i) {
            const auto &p=need[i];
            if (numMissed==1 && i==0) { es[s.d+i]=term(p.b,p.a); continue; }
            if (p.a<=0) continue;
            int c=2050000000, r=g.target[p.u];
            for (int h=0;h<horizon-s.d && p.prior[h];++h) if (r-h<p.rank) {
                int b=p.prior[h];
                int score=b<0 ? g.hist[-b].score : s.lo[b];
                c=min(c,score+abs(g.timeOf(b)-g.timeOf(p.a)));
            }
            int b=p.b, score=b<0 ? g.hist[-b].score : s.lo[b];
            if (score<LIMIT) c=min(c,score+1+(g.T+s.d+1-g.timeOf(p.a)));
            es[s.d+i]={0,p.a,c};
        }
        // Two fees across the same free score telescope. Even when their
        // independent minima conflict, the sum of their exponents has a bound.
        array<int,K> improved=bounds;
        unsigned used=0;
        for (int i=0;i<nb;++i) if (es[i].plus && !(used>>i&1)) {
            for (int j=0;j<nb;++j) if (j!=i && !(used>>j&1) && es[i].plus==es[j].minus) {
                int a=es[i].minus, b=es[j].plus;
                int gap=b==a ? 0 : s.lo[b]-s.hi[a];
                if (a && b && v.position[b]<v.position[a]) gap=max(gap,v.strict[a]-v.strict[b]);
                long long sum=(long long)es[i].base+es[j].base+gap;
                if (sum<=(long long)bounds[i]+bounds[j]) continue;
                int x=int(clamp(sum/2,(long long)bounds[i],sum-bounds[j]));
                improved[i]=x; improved[j]=int(sum-x);
                used|=(1u<<i)|(1u<<j);
                break;
            }
        }
        if (!used) return true;
        SmallSum lb;
        for (int i=0;i<nb;++i) lb.add(improved[i]);
        return lb<best;
    }
    void collect(const Shape &s, const vector<int> &active, const SmallSum &merit) {
        int extras=0;
        uint32_t hash=12347;
        for (int k=0;k<s.d;++k) {
            int j=s.order[k];
            extras+=!s.deadline[j];
            hash=(hash ^ uint32_t(s.owner[j]*71+j))*16777619u;
            hash=(hash ^ uint32_t(s.lo[j]))*16777619u;
            hash=(hash ^ uint32_t(s.hi[j]))*16777619u;
        }
        BeamNode node{s,{},merit,hash};
        auto &bucket=beam[extras];
        if (bucket.size()>=32 && !betterNode(node,bucket.front())) return;
        for (const auto &entry:bucket) if (entry.tie==hash) return;
        node.active=active;
        if (bucket.size()>=32) {
            pop_heap(bucket.begin(),bucket.end(),betterNode);
            bucket.pop_back();
        }
        bucket.push_back(std::move(node));
        push_heap(bucket.begin(),bucket.end(),betterNode);
    }
    // In a one-move-per-owner schedule every fee has a historical negative
    // endpoint. Defer the gaps between historical records until an actual rank
    // query needs them. The smallest jointly feasible scores minimize all fees.
    void deferred(Shape s) {
        if (stopped) return;
        if (!(++calls&63u) && clock()>=stopAt) { stopped=true; return; }
        View v;
        vector<Player> pending;
        for (int k=s.d;k<horizon;++k) pending.push_back({guide[k],0,0,0});
        if (!finalBounds(s,pending) || !view(s,v)) return;
        SmallSum paid;
        for (int j=1;j<=s.d;++j) paid.add(minimumExponent(s,v,s.b[j],s.a[j]));
        if (!(paid<best)) return;
        if (s.d==horizon) { recordBest(s,v,paid); return; }
        struct Pivot { int id, above, lo, hi, e; };
        array<Pivot,2*K+1> options{};
        array<int,K> visibleNow{};
        int count=0, numVisible=0;
        SmallSum rest=paid;
        for (int t=s.d;t<horizon;++t) {
            int u=guide[t], r=g.target[u], a=-g.best[u], omitted=0;
            int ma=g.hist[-a].score, ta=g.timeOf(a);
            array<int,K> visible{}, future{};
            int seen=0, later=0;
            for (int k=0;k<s.d;++k) {
                int id=s.order[k];
                if (s.deadline[id]<=r) ++omitted;
                else visible[seen++]=id;
            }
            for (int k=s.d;k<t;++k) {
                if (g.target[guide[k]]<=r) ++omitted;
                else future[later++]=k;
            }
            r-=omitted;
            if (r<=0) return;
            int cheapest=2050000000;
            if (t==s.d) { visibleNow=visible; numVisible=seen; }
            for (int k=0;k<=seen+later && r-k>0;++k) {
                int h=r-k, score=g.hist[h].score;
                int least=0, most=later;
                for (int i=0;i<seen;++i) {
                    least+=s.lo[visible[i]]>score;
                    most+=s.hi[visible[i]]>score;
                }
                for (int i=0;i<later;++i) least+=pending[future[i]-s.d].floor>score;
                if (least>k || most<k) continue;
                int e=score-ma+abs(ta-g.hist[h].time);
                cheapest=min(cheapest,e);
                if (t==s.d) options[count++]={-h,k,score,score,e};
            }
            for (int k=0;k<seen;++k) {
                int id=visible[k], h=r-k-1;
                if (h<0) break;
                int lo=max(s.lo[id],g.hist[h+1].score+1);
                int hi=s.hi[id];
                if (h>later) hi=min(hi,g.hist[h-later].score);
                if (lo>hi) continue;
                int e=lo-ma+g.timeOf(id)-ta;
                cheapest=min(cheapest,e);
                if (t==s.d) options[count++]={id,0,lo,hi,e};
            }
            for (int i=0;i<later;++i) {
                int k=future[i],score=max(pending[k-s.d].floor,g.hist[r].score+1);
                if (score<=LIMIT) cheapest=min(cheapest,score-ma+g.T+k+1-ta);
            }
            if (cheapest>=2050000000) return;
            if (t!=s.d) rest.add(cheapest);
        }
        if (!(rest<best)) return;
        int j=s.d+1, u=guide[s.d], a=-g.best[u];
        int low=pending[0].floor, high=LIMIT;
        int small=previousDeadline[u];
        low=max(low,small ? g.hist[small].score : LIMIT);
        sort(options.begin(),options.begin()+count,[](Pivot x,Pivot y){return x.e<y.e;});
        for (int i=0;i<count && !stopped;++i) {
            Pivot p=options[i];
            SmallSum lb=rest; lb.add(p.e);
            if (!(lb<best)) break;
            Shape next=s;
            if (p.id<0) {
                if (p.above) {
                    int id=visibleNow[p.above-1]; next.lo[id]=max(next.lo[id],p.lo+1);
                }
                if (p.above<numVisible) {
                    int id=visibleNow[p.above]; next.hi[id]=min(next.hi[id],p.hi);
                }
            } else { next.lo[p.id]=p.lo; next.hi[p.id]=p.hi; }
            next.a[j]=a; next.b[j]=p.id; next.owner[j]=u; next.deadline[j]=g.target[u];
            next.d=j;
            for (int k=s.d;k>=0 && !stopped;--k) {
                next.lo[j]=max(low,k<s.d ? next.lo[s.order[k]]+1 : 1);
                next.hi[j]=min(high,k ? next.hi[s.order[k-1]] : LIMIT);
                if (next.lo[j]>next.hi[j]) continue;
                copy(s.order.begin(),s.order.begin()+k,next.order.begin());
                next.order[k]=j;
                copy(s.order.begin()+k,s.order.begin()+s.d,next.order.begin()+k+1);
                deferred(next);
            }
        }
    }
    void search(Shape s, const vector<int> &active, bool refined = false) {
        if (stopped) return;
        if (!(++calls & 127u) && clock() >= stopAt &&
            (!requireCandidate || best.bit[0]!=2100000000)) { stopped=true; return; }
        View v;
        if (!view(s, v)) return;
        SmallSum lower;
        for (int j = 1; j <= s.d; ++j)
            lower.add(minimumExponent(s, v, s.b[j], s.a[j]));
        if (!(lower < best)) return;
        int left = horizon - s.d;
        vector<Player> missed, waiting, available;
        for (int u : active) {
            Player p = inspect(s, v, u);
            if (!p.b) return;
            if (!guide.empty() && find(guide.begin()+min(s.d,guideTail),guide.end(),u)==guide.end()) {
                if (p.rank>g.target[u]) return;
                freeze(s,u,p.a);
                continue;
            }
            for (int j = 1; j <= s.d; ++j) if (s.owner[j] == u) { p.owed = true; break; }
            if (p.rank > g.target[u]) {
                missed.push_back(p);
                if (int(missed.size()) > left) return;
            } else if (p.owed) {
                if (g.target[u] - p.rank + 1 >= left) return;
                waiting.push_back(p);
            } else if (g.target[u] - p.rank + 1 >= left) freeze(s, u, p.a);
            else available.push_back(p);
        }
        if (missed.empty()) {
            if (waiting.empty()) complete(s, v, lower);
            return;
        }
        int mandatory = int(missed.size() + waiting.size());
        if (mandatory > left) return;
        vector<Player> need = missed;
        need.insert(need.end(), waiting.begin(), waiting.end());
        for (;;) {
            if (!finalBounds(s, need)) return;
            array<int, K> floors{};
            int total = 0;
            for (int j = 1; j <= s.d; ++j) floors[total++] = s.lo[j];
            for (auto &p : need) floors[total++] = p.floor;
            sort(floors.begin(), floors.begin()+total, greater<int>());
            for (int k = 0; k < total; ++k) if (floors[k] > s.cap[k+1]) return;
            size_t keep = 0;
            for (auto p : available) {
                int before = int(lower_bound(floors.begin(), floors.begin()+total,
                                        g.hist[-p.a].score, greater<int>()) - floors.begin());
                if (-p.a + before > g.target[p.u]) {
                    waiting.push_back(p);
                    need.push_back(p);
                } else available[keep++] = p;
            }
            if (keep == available.size()) break;
            available.resize(keep);
            mandatory = int(need.size());
            if (mandatory > left) return;
        }
        if (!view(s,v)) return;
        lower.size = 0;
        for (int j = 1; j <= s.d; ++j)
            lower.add(minimumExponent(s, v, s.b[j], s.a[j]));
        const bool tight = mandatory == left;
        if (tight) {
            for (auto &p : available) freeze(s, p.u, p.a);
            available.clear();
            if (equalDeadline(s, v, need)) return;
        }
        auto futureFloor = [&](const Player &p) {
            if (!tight) return 1;
            int f = LIMIT+1;
            for (auto &w : need) if (g.target[w.u] > g.target[p.u]) f = min(f, w.floor);
            return f;
        };
        array<int,K> bounds{};
        int nb = 0;
        for (int j = 1; j <= s.d; ++j) bounds[nb++] = minimumExponent(s,v,s.b[j],s.a[j]);
        for (size_t k = 0; k < missed.size(); ++k) {
            missed[k].floor = need[k].floor;
            bounds[nb] = nextLower(s, v, missed[k], missed.size() == 1, futureFloor(missed[k]));
            lower.add(bounds[nb++]);
        }
        for (auto &p : waiting) {
            bounds[nb] = nextLower(s, v, p, false, futureFloor(p));
            lower.add(bounds[nb++]);
        }
        if (!(lower < best)) return;
        if (!pairedBound(s,v,need,bounds,nb,missed.size())) return;
        if (!affordableSlots(s,v,need,bounds,lower)) return;
        if (!refined && best.bit[0] != 2100000000) {
            bool changed = false;
            for (int j = 1; j <= s.d; ++j) {
                int a = s.a[j], b = s.b[j], dt = abs(g.timeOf(a)-g.timeOf(b));
                int maxB = b < 0 ? g.hist[-b].score : s.hi[b];
                int minB = b < 0 ? maxB : s.lo[b];
                int minA = a < 0 ? g.hist[-a].score : s.lo[a];
                int maxA = a < 0 ? minA : s.hi[a];
                if (maxB - minA + dt <= bounds[j-1]) continue;
                SmallSum rest;
                for (int k = 0; k < nb; ++k) if (k != j-1) rest.add(bounds[k]);
                SmallSum largest = rest;
                largest.add(maxB - minA + dt);
                if (largest < best) continue;
                int gap = best.highestAffordable(rest) - dt;
                if (maxA + (long long)gap < minB) return;
                if (b > 0 && maxA + (long long)gap < s.hi[b]) {
                    s.hi[b] = maxA + gap; changed = true;
                }
                if (a > 0 && minB - (long long)gap > s.lo[a]) {
                    s.lo[a] = minB - gap; changed = true;
                }
            }
            if (changed) { search(s,active,true); return; }
            for (int i=0;i<int(need.size());++i) {
                const auto &p=need[i];
                int a=p.a;
                if (a<0 || s.lo[a]==s.hi[a]) continue;
                int original=s.hi[a];
                s.hi[a]=s.lo[a];
                int weak=nextLower(s,v,p,missed.size()==1 && missed[0].u==p.u,futureFloor(p));
                s.hi[a]=original;
                SmallSum rest;
                for (int k=0;k<nb;++k) if (k!=s.d+i) rest.add(bounds[k]);
                SmallSum probe=rest; probe.add(weak);
                if (probe<best) continue;
                int cap=best.highestAffordable(rest);
                // Raising this best score by one can lower any possible next
                // fee exponent by at most one.
                s.lo[a]+=weak-cap;
                if (s.lo[a]>original) return;
                changed=true;
            }
            if (changed) { search(s,active,true); return; }
        }
        if (beamDepth==s.d && beamDepth) {
            SmallSum merit; merit.add(2100000000);
            for (int i=0;i<int(missed.size());++i) {
                SmallSum mark;
                for (int k=0;k<nb;++k)
                    mark.add(k==s.d+i ? minimumExponent(s,v,missed[i].b,missed[i].a) : bounds[k]);
                if (mark<merit) merit=mark;
            }
            if (merit<best) collect(s,active,merit);
            return;
        }
        if (!beamDepth && guide.empty() && dominated(s,active)) return;
        // Prefer an immediate payment that loses the least against its
        // optimistic future price, with larger unavoidable payments first.
        sort(missed.begin(), missed.end(), [&](auto p, auto q) {
            int ep=minimumExponent(s,v,p.b,p.a), eq=minimumExponent(s,v,q.b,q.a);
            int fp=nextLower(s,v,p,false,futureFloor(p)), fq=nextLower(s,v,q,false,futureFloor(q));
            if ((ep==fp)!=(eq==fq)) return ep==fp;
            if (ep==fp && eq==fq) return ep>eq;
            return ep!=eq ? ep<eq : fp>fq;
        });
        const int j = s.d + 1;
        for (const Player &who : missed) {
            if (stopped || !(lower < best)) return;
            if (!guide.empty() && j<=guideTail && guide[j-1]!=who.u) continue;
            SmallSum childBound;
            for (int t = 1; t <= s.d; ++t)
                childBound.add(minimumExponent(s, v, s.b[t], s.a[t]));
            for (const Player &p : missed)
                childBound.add(p.u == who.u ? minimumExponent(s, v, p.b, p.a)
                                            : nextLower(s, v, p, false, futureFloor(p)));
            for (auto &p : waiting) childBound.add(nextLower(s, v, p, false, futureFloor(p)));
            if (!(childBound < best)) continue;
            for (int final = 1; final >= int(tight); --final) {
            if (!guide.empty() && final!=int(guideFinal[j])) continue;
            vector<int> nextActive, cut;
            auto retain = [&](const Player &p) {
                nextActive.push_back(p.u);
                if (final && g.target[who.u] <= g.target[p.u]) return;
                for (int k = 0; k <= left && p.prior[k]; ++k) {
                    int b = p.prior[k];
                    if (b < 0) cut.push_back(g.hist[-b].score);
                }
            };
            for (const auto &p : available) retain(p);
            for (const auto &p : waiting) retain(p);
            for (const auto &p : missed) if (!final || p.u != who.u) retain(p);
            if (!final && who.a < 0) cut.push_back(g.hist[-who.a].score);
            cut.push_back(LIMIT);
            sort(cut.begin(), cut.end());
            cut.erase(unique(cut.begin(), cut.end()), cut.end());
            s.owner[j] = who.u; s.a[j] = who.a; s.b[j] = who.b;
            s.deadline[j] = final ? g.target[who.u] : 0;
            const int threshold = who.b < 0 ? g.hist[-who.b].score : s.hi[who.b];
            int canonicalFloor=1;
            if (final) {
                int smaller=previousDeadline[who.u];
                if (!smaller) canonicalFloor=LIMIT;
                else {
                    int h=smaller;
                    for (int k=0;k<s.d;++k) {
                        int other=s.order[k];
                        int rank=before(s.lo[other])+k+1;
                        if (rank==smaller) { h=-other; break; }
                        if (rank>smaller) break;
                        --h;
                    }
                    canonicalFloor=h>0 ? g.hist[h].score : s.lo[-h];
                }
            }
            // The first pass tries scores that immediately meet the target,
            // starting at its lower boundary. The second pass includes bridges.
            int pivot = int(upper_bound(cut.begin(), cut.end(), threshold) - cut.begin());
            if (!final && pivot) --pivot;
            int lowestTarget=LIMIT, priorOwner=0;
            for (auto list : {&missed,&waiting,&available}) for (const auto &p : *list)
                lowestTarget=min(lowestTarget,p.b<0 ? g.hist[-p.b].score : s.lo[p.b]);
            for (int t=s.d;t>0;--t) if (s.owner[t]==who.u) { priorOwner=t; break; }
            for (int w = 0; w < int(cut.size()); ++w) {
                if (stopped || !(childBound < best)) break;
                int c = (w + pivot) % int(cut.size());
                int lo = c ? cut[c-1]+1 : 1, hi = cut[c];
                // Raise a final record at least to the preceding tighter
                // deadline's score. It stays behind that prefix when raised;
                // looser deadlines never charge this final as their endpoint.
                if (final) lo = max({lo, who.floor, canonicalFloor});
                if (!final) hi = min(hi, LIMIT-1);
                if (lo > hi || (final && who.b < 0 && hi <= threshold)) continue;
                if (!final) {
                    int ownMin = who.a < 0 ? g.hist[-who.a].score : s.lo[who.a];
                    if (hi<=ownMin && hi<=lowestTarget) continue;
                }
                for (int k = s.d; k >= 0; --k) {
                    int lb = lo, ub = min(hi, s.cap[k+1]);
                    if (k) ub = min(ub, s.hi[s.order[k-1]]);
                    if (k < s.d) lb = max(lb, s.lo[s.order[k]] + 1);
                    if (final) {
                        int h = g.target[who.u] - k;
                        if (h <= 0) continue;
                        lb = max(lb, g.hist[h].score + 1);
                    }
                    if (lb > ub) continue;
                    if (priorOwner && who.a==priorOwner && s.hidden[priorOwner] &&
                        s.b[priorOwner]==who.b && (final || k<=v.position[priorOwner])) continue;
                    Shape child = s;
                    child.lo[j] = lb; child.hi[j] = ub; child.d = j;
                    child.hidden[j] = !final && ub<=lowestTarget;
                    for (int pos = s.d; pos > k; --pos) child.order[pos] = s.order[pos-1];
                    child.order[k] = j;
                    search(child, nextActive);
                }
            }
            }
        }
    }
public:
    explicit General(const Instance &instance) : g(instance), firstDeadline(g.M+1),
        previousDeadline(g.n+1) {
        vector<int> sensitive;
        for (int u=1;u<=g.n;++u)
            if (g.best[u]+(LIMIT-g.T)>g.target[u]) sensitive.push_back(g.target[u]);
        sort(sensitive.begin(),sensitive.end());
        if (!sensitive.empty()) firstDeadline=sensitive.front();
        for (int u=1;u<=g.n;++u) {
            auto it=lower_bound(sensitive.begin(),sensitive.end(),g.target[u]);
            if (it!=sensitive.begin()) previousDeadline[u]=*prev(it);
        }
        best.add(2100000000);
    }
    int solve() {
        int H = LIMIT - g.T, need = 0;
        for (int i = 1; i <= g.n; ++i) need += g.best[i] > g.target[i];
        if (!need) return 0;
        const clock_t start=clock();
        const double allowance=H<=5 ? 0.85 : 1.77;
        const double pacing=H<=5 ? 0.48 : 1.0;
        const clock_t end=start+clock_t(allowance*CLOCKS_PER_SEC);
        auto initial = [&]() {
            Shape s;
            s.cap.fill(LIMIT);
            vector<int> active;
            // A displaced historical best can only be rescued by its owner.
            // Anyone further down with at most as much slack also needs a move.
            vector<int> byRank(g.n);
            iota(byRank.begin(), byRank.end(), 1);
            sort(byRank.begin(), byRank.end(), [&](int u, int w){ return g.best[u] > g.best[w]; });
            array<int, K + 1> suffix{};
            for (int u : byRank) {
                int slack = g.target[u] - g.best[u];
                if (slack < 0) { active.push_back(u); continue; }
                if (slack + 1 < horizon) {
                    for (int d = slack; d < horizon; ++d) ++suffix[d];
                    if (need + suffix[slack] <= horizon) { active.push_back(u); continue; }
                }
                freeze(s, u, -g.best[u]);
            }
            return pair<Shape,vector<int>>{s,std::move(active)};
        };
        stopAt=start+clock_t(0.30*pacing*CLOCKS_PER_SEC);
        for (horizon=need; horizon<=H; ++horizon) {
            auto [s,active]=initial();
            search(s,active);
            if (stopped) break;
        }
        if (!stopped) return best.modulo();
        horizon=H;
        auto [s,active]=initial();
        auto improveOrder = [&](clock_t until) {
            vector<vector<int>> tried, candidates;
            vector<int> center;
            vector<pair<Shape,vector<int>>> roots(H+1);
            vector<char> ready(H+1);
            int at=0;
            while (!bestOrder.empty() && clock()<until) {
                if (center!=bestOrder) {
                    center=bestOrder;
                    candidates.clear(); at=0;
                    int len=int(center.size());
                    vector<int> sites(len);
                    iota(sites.begin(),sites.end(),0);
                    stable_sort(sites.begin(),sites.end(),[&](int a,int b){
                        return bestPrices[a+1]>bestPrices[b+1];
                    });
                    if (len<H) {
                        vector<int> owners;
                        for (int k:sites)
                            if (find(owners.begin(),owners.end(),center[k])==owners.end())
                                owners.push_back(center[k]);
                        for (int k:sites) for (int u:owners) {
                            auto candidate=center;
                            candidate.insert(candidate.begin()+k,u);
                            candidates.push_back(std::move(candidate));
                        }
                        for (int u:owners) { auto p=center; p.push_back(u); candidates.push_back(std::move(p)); }
                    }
                    for (int i:sites) if (count(center.begin(),center.end(),center[i])>1)
                        for (int j:sites) if (center[i]!=center[j]) {
                            auto p=center; p[i]=center[j]; candidates.push_back(std::move(p));
                        }
                    for (int shift=1;shift<len;++shift) for (int k:sites) {
                        int dest=(k+shift)%len;
                        auto p=center;
                        p.erase(p.begin()+k); p.insert(p.begin()+dest,center[k]);
                        candidates.push_back(std::move(p));
                    }
                    for (int i:sites) for (int j:sites) if (i<j && center[i]!=center[j]) {
                        auto p=center; swap(p[i],p[j]); candidates.push_back(std::move(p));
                    }
                }
                if (at==int(candidates.size())) break;
                auto &candidate=candidates[at++];
                if (find(tried.begin(),tried.end(),candidate)!=tried.end()) continue;
                tried.push_back(candidate);
                guide=candidate; horizon=int(guide.size());
                guideTail=0;
                for (int k=0;k<horizon;++k) {
                    guideFinal[k+1]=find(guide.begin()+k+1,guide.end(),guide[k])==guide.end();
                    if (!guideFinal[k+1]) guideTail=k+1;
                }
                if (!ready[horizon]) { roots[horizon]=initial(); ready[horizon]=true; }
                stopped=false;
                stopAt=min(until,clock()+clock_t(0.006*CLOCKS_PER_SEC));
                if (horizon==need) deferred(roots[horizon].first);
                else search(roots[horizon].first,roots[horizon].second);
            }
            guide.clear(); horizon=H; stopped=false;
        };
        improveOrder(start+clock_t(0.55*pacing*CLOCKS_PER_SEC));
        // Seed the full horizon with diverse legal completions before devoting
        // the remaining time to exact branch-and-bound.
        vector<BeamNode> parents{{s,active,{},0}};
        for (beamDepth=1;beamDepth<=H && !parents.empty();++beamDepth) {
            stopped=false;
            stopAt=start+clock_t((0.55 + 0.24*beamDepth/H)*pacing*CLOCKS_PER_SEC);
            for (auto &p:parents) {
                search(p.shape,p.active);
                if (stopped) break;
            }
            parents.clear();
            for (auto &bucket:beam) {
                for (auto &p:bucket) parents.push_back(std::move(p));
                bucket.clear();
            }
            sort(parents.begin(),parents.end(),betterNode);
        }
        beamDepth=0; stopped=false;
        improveOrder(start+clock_t(0.95*pacing*CLOCKS_PER_SEC));
        requireCandidate=true; stopAt=end;
        // An interrupted subtree cannot be reused as an exhaustive memo entry.
        memo.clear();
        search(s,active);
        return best.modulo();
    }
};

int main() {
    Input in;
    Instance g;
    g.n = in.integer(); g.M = in.integer(); int form = in.integer();
    g.target.resize(g.n + 1); g.best.resize(g.n + 1);
    for (int i = 1; i <= g.n; ++i) g.target[i] = in.integer();
    g.hist.resize(g.M + 1);
    for (int h = 1; h <= g.M; ++h) {
        auto &r = g.hist[h];
        r.owner = in.integer(); r.score = in.integer(); r.time = in.integer();
        g.T = max(g.T, r.time);
    }
    sort(g.hist.begin() + 1, g.hist.end(), [](auto a, auto b) {
        return a.score != b.score ? a.score > b.score : a.time < b.time;
    });
    for (int h = g.M; h >= 1; --h) g.best[g.hist[h].owner] = h;
    printf("%d\n", form ? fixedForm(g, in) : General(g).solve());
    return 0;
}
