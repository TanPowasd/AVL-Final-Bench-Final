#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using std::array;
using std::vector;

namespace rabbit {

// A cell stores two cube coordinates and the bipartition bit. A one-step
// move changes exactly one cube coordinate. Even a 5000-turn run cannot
// change either stored coordinate by more than 5000.
constexpr int side = 16384, origin = side / 2;
constexpr int dx = 2 * side, dy = 2;
constexpr array<int, 6> two{dx, -dx, dy, -dy, dx - dy, dy - dx};
constexpr int impossible = 10;

int cellId(int x, int y, int sideBit) {
    return (x + origin) * dx + (y + origin) * dy + sideBit;
}
int cx(int p) { return p / dx - origin; }
int cy(int p) { return (p / 2) % side - origin; }
int cz(int p) { return 1 + (p & 1) - cx(p) - cy(p); }
int distance(int p, int q) {
    return std::abs(cx(p)-cx(q)) + std::abs(cy(p)-cy(q)) + std::abs(cz(p)-cz(q));
}
void outputCell(int p) {
    std::cout << ' ' << cx(p) - cz(p) << ' ' << cy(p) - cz(p);
}
array<int, 3> adjacent(int p) {
    int s = (p & 1) ? -1 : 1;
    return {p + s, p + s * (dx + 1), p + s * (dy + 1)};
}

struct Cell {
    unsigned char occupied = 0, forbidden = 0, blockedOne = 0, blockedTwo = 0;
    unsigned char primality = 0;
    int stamp = 0, index = 0, lastSeen = -1000;
    float visits = 0;
};

class Board {
    static constexpr int tile = 32, across = side / tile;
    using Tile = array<Cell, 2 * tile * tile>;
    vector<std::unique_ptr<Tile>> tiles;
    vector<int> primes;

    bool primeInteger(int n) const {
        if (n < 2) return false;
        for (int f : primes) {
            if (f * f > n) break;
            if (n % f == 0) return false;
        }
        return true;
    }

public:
    uint64_t signature = 0;
    static uint64_t mix(uint64_t v) {
        v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
        v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
        return v ^ (v >> 31);
    }
    Board() : tiles(across * across) {
        for (int n = 2; n <= 24000; ++n)
            if (primeInteger(n)) primes.push_back(n);
    }
    Cell& operator[](int p) {
        int x = p / dx, y = (p / 2) % side;
        auto& t = tiles[(x / tile) * across + y / tile];
        if (!t) t = std::make_unique<Tile>();
        return (*t)[((x % tile) * tile + y % tile) * 2 + (p & 1)];
    }
    bool prime(int p) {
        Cell& c = (*this)[p];
        if (!c.primality) {
            int a = cx(p) - cz(p), b = cy(p) - cz(p);
            bool pr;
            if (!a || !b || a == b) {
                int r = std::max(std::abs(a), std::abs(b));
                pr = r % 3 == 2 && primeInteger(r);
            } else {
                pr = primeInteger(a*a - a*b + b*b);
            }
            c.primality = pr ? 2 : 1;
        }
        return c.primality == 2;
    }
    bool legal(int p) {
        Cell& c = (*this)[p];
        return !c.occupied && !c.forbidden;
    }
    int degree(int p) {
        Cell& c = (*this)[p];
        return 3 - c.blockedOne + (prime(p) ? 6 - c.blockedTwo : 0);
    }
    template<class Fn>
    void moves(int p, Fn fn) {
        for (int q : adjacent(p)) if (!(*this)[q].occupied) fn(q);
        if (prime(p)) for (int d : two) if (!(*this)[p+d].occupied) fn(p+d);
    }
    // Every new pair of occupied cells bans its possible third points.
    // Counts let the planner undo speculative placements exactly.
    void mark(int p, int delta) {
        signature ^= mix(p);
        (*this)[p].occupied += delta;
        for (int q : adjacent(p)) (*this)[q].blockedOne += delta;
        for (int d : two) {
            Cell& q = (*this)[p+d];
            q.blockedTwo += delta;
            if (q.occupied) {
                (*this)[p-d].forbidden += delta;
                (*this)[p+2*d].forbidden += delta;
            }
            if ((*this)[p+2*d].occupied) q.forbidden += delta;
        }
    }
    bool compatible(int p, int q) {
        if (!legal(p) || !legal(q) || p == q) return false;
        for (int d : two) {
            if (q == p+d && ((*this)[p-d].occupied || (*this)[q+d].occupied)) return false;
            if (q == p+2*d && (*this)[p+d].occupied) return false;
        }
        return true;
    }
    int finish(int p, array<int, 2>* result = nullptr) {
        int n = degree(p);
        if (n > 2) return impossible;
        array<int, 2> out{};
        int k = 0;
        moves(p, [&](int q) { out[k++] = q; });
        if ((n >= 1 && !legal(out[0])) || (n == 2 && !compatible(out[0], out[1])))
            return impossible;
        if (result) *result = out;
        return n;
    }
    array<bool, 12> unbannedAround(int p) {
        array<bool, 12> available{};
        int k = 0;
        for (int d : two) for (int step : {1, 2}) available[k++] = legal(p + d * step);
        return available;
    }
    // An adjacent pair of permanently unplaceable cells can let the rabbit
    // alternate indefinitely. Reject setup moves that grant it such a pair.
    double geometryCost(int p, const array<bool, 12>& before) {
        double cost = 0;
        int k = 0;
        for (int d : two) for (int step : {1, 2}) {
            int q = p + d * step;
            if (!before[k++] || !(*this)[q].forbidden) continue;
            cost += prime(q) ? 0.009 : 0.003;
            for (int v : adjacent(q))
                if (!(*this)[v].occupied && (*this)[v].forbidden) return 3;
            if (prime(q)) for (int e : two) {
                int v = q + e;
                if (!(*this)[v].occupied && (*this)[v].forbidden && prime(v)) return 3;
            }
        }
        return cost;
    }
    bool refuge(int p) {
        if (!(*this)[p].forbidden) return false;
        for (int q : adjacent(p))
            if (!(*this)[q].occupied && (*this)[q].forbidden) return true;
        if (prime(p)) for (int d : two) {
            int q = p+d;
            if (!(*this)[q].occupied && (*this)[q].forbidden && prime(q)) return true;
        }
        return false;
    }
};

struct Hypothesis { int p; double weight; };
using Belief = vector<Hypothesis>;
struct Action {
    int k = 0;
    array<int, 2> p{};
    bool contains(int v) const { return (k >= 1 && p[0] == v) || (k == 2 && p[1] == v); }
};

struct Node {
    int p, depth, degree = 0;
    bool prime = false;
    array<int, 9> next{};
    array<float, 9> weights{};
    double traffic = 0, proposal = 0;
};

int coordinate(int p,int axis) { return axis==0?cx(p):axis==1?cy(p):cz(p); }
int boxDistance(int p,int q) {
    return std::max({std::abs(cx(p)-cx(q)),std::abs(cy(p)-cy(q)),std::abs(cz(p)-cz(q))});
}

struct Chamber {
    vector<int> placements;
    int axis=-1, level=0;
    std::unique_ptr<Chamber> lower,upper;
};

class Fences {
    using Edge=std::pair<int,int>;
    Board& board;
    int fuel=0;
    std::chrono::steady_clock::time_point deadline;
    bool expired() {
        return --fuel<0 || ((fuel&255)==0 && std::chrono::steady_clock::now()>deadline && (fuel=0)==0);
    }
    template<class Fn> void undirected(int p,Fn fn) {
        for(int q:adjacent(p)) if(!board[q].occupied) fn(q);
        for(int d:two) if(!board[p+d].occupied && (board.prime(p)||board.prime(p+d))) fn(p+d);
    }
    // Every crossing edge needs one occupied endpoint. Forced endpoints and
    // shared endpoints keep this vertex-cover search small on a thin band.
    bool cover(const vector<Edge>& edges, vector<int>& placed, int& allowance,
               const std::function<bool()>& done, const std::unordered_set<int>* protectedRegion) {
        if(--allowance<0 || expired()) return false;
        int a=-1,b=-1;
        for(auto [p,q]:edges) {
            if(board[p].occupied || board[q].occupied) continue;
            bool x=board.legal(p),y=board.legal(q);
            if(!x && !y) return false;
            if(!x || !y) {a=x?p:q;b=-1;break;}
            if(a<0) {a=p;b=q;}
        }
        if(a<0) return done();
        if(b>=0) {
            int da=0,db=0;
            for(auto [p,q]:edges) if(!board[p].occupied && !board[q].occupied) {
                da+=(p==a || q==a); db+=(p==b || q==b);
            }
            if(db>da) std::swap(a,b);
        }
        for(int p:{a,b}) {
            if(p<0) continue;
            auto before=board.unbannedAround(p);
            board.mark(p,1);
            bool safe=true;
            if(protectedRegion) {
                int i=0;
                for(int d:two) for(int j:{1,2}) {
                    int q=p+j*d;
                    if(!before[i++] || !board[q].forbidden || !protectedRegion->count(q)) continue;
                    for(int v:adjacent(q)) if(protectedRegion->count(v) &&
                        !board[v].occupied && board[v].forbidden) safe=false;
                    if(board.prime(q)) for(int e:two) {
                        int v=q+e;
                        if(protectedRegion->count(v) && !board[v].occupied && board[v].forbidden && board.prime(v))
                            safe=false;
                    }
                }
            }
            placed.push_back(p);
            bool ok=safe && cover(edges,placed,allowance,done,protectedRegion);
            placed.pop_back();board.mark(p,-1);
            if(ok) return true;
        }
        return false;
    }
    struct Split { int axis,level; double cost; vector<Edge> edges; };
    std::unique_ptr<Chamber> divide(const vector<int>& region) {
        if(expired()) return {};
        std::unordered_set<int> mask(region.begin(),region.end());
        vector<Edge> mutual,all;
        for(int p:region) if(!board[p].occupied) undirected(p,[&](int q){
            if(q<=p || !mask.count(q)) return;
            all.emplace_back(p,q);
            if(distance(p,q)==1 || (board.prime(p)&&board.prime(q))) mutual.emplace_back(p,q);
        });
        if(mutual.empty()) return std::make_unique<Chamber>();
        vector<int> placements;
        auto plan=std::make_unique<Chamber>();
        if(mutual.size()<=80) {
            int work=region.size()<22?380:110;
            if(cover(mutual,placements,work,[&](){plan->placements=placements;return true;},nullptr))
                return plan;
        }
        vector<Split> splits;
        for(int axis=0;axis<3;++axis) {
            int low=coordinate(region[0],axis),high=low;
            for(int p:region) {low=std::min(low,coordinate(p,axis));high=std::max(high,coordinate(p,axis));}
            for(int level=low;level<high;++level) {
                int l=0,total=0;
                for(int p:region) if(!board[p].occupied){++total;l+=coordinate(p,axis)<=level;}
                if(!l || total==l) continue;
                vector<Edge> cut;
                bool possible=true;
                for(auto [p,q]:all) if((coordinate(p,axis)<=level)!=(coordinate(q,axis)<=level)) {
                    cut.emplace_back(p,q);
                    if(!board.legal(p)&&!board.legal(q)) possible=false;
                }
                if(possible) {
                    double cost=(cut.size()+1.0)/(2.0+std::min(l,total-l));
                    splits.push_back({axis,level,cost,std::move(cut)});
                }
            }
        }
        std::sort(splits.begin(),splits.end(),[](auto& a,auto& b){return a.cost<b.cost;});
        for(auto& s:splits) {
            if(fuel<=0) break;
            int work=180;
            int variants=0;
            bool ok=cover(s.edges,placements,work,[&](){
                if(++variants>4) {work=0;return false;}
                vector<int> low,high;
                for(int p:region) if(!board[p].occupied)
                    (coordinate(p,s.axis)<=s.level?low:high).push_back(p);
                vector<int>* first=&low,*second=&high;
                if(low.size()<high.size()) std::swap(first,second);
                auto u=divide(*first); if(!u) return false;
                auto v=divide(*second); if(!v) return false;
                if(first!=&low) u.swap(v);
                plan->placements=placements;plan->axis=s.axis;plan->level=s.level;
                plan->lower=std::move(u);plan->upper=std::move(v);
                return true;
            },&mask);
            if(ok) return plan;
        }
        return {};
    }
public:
    explicit Fences(Board& b):board(b){}
    struct Enclosure {
        int center=0,radius=0;
        vector<int> walls;
        std::unique_ptr<Chamber> interior;
    };
    Enclosure design(int center,int radius,int work,int ms,bool sealed=true) {
        fuel=work;deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);
        Enclosure kit;kit.center=center;kit.radius=radius;
        vector<int> region,placed;
        vector<Edge> edges;
        for(int x=cx(center)-radius;x<=cx(center)+radius;++x)
            for(int y=cy(center)-radius;y<=cy(center)+radius;++y)
                for(int bit:{0,1}) {
                    int p=cellId(x,y,bit);
                    if(boxDistance(p,center)>radius||board[p].occupied)continue;
                    region.push_back(p);
                    board.moves(p,[&](int q){if(boxDistance(q,center)>radius) edges.emplace_back(p,q);});
                }
        std::unordered_set<int> mask(region.begin(),region.end());
        if(!sealed) {kit.interior=divide(region);return kit;}
        int allowance=work;
        cover(edges,placed,allowance,[&](){
            vector<int> open;
            for(int q:region) if(!board[q].occupied) open.push_back(q);
            auto tree=divide(open);
            if(!tree) return false;
            kit.walls=placed;kit.interior=std::move(tree);
            return true;
        },&mask);
        return kit;
    }
};

class Hunter {
    Board board;
    Belief belief{{cellId(1, 0, 0), 1.0}};
    int turn = 0, bank = 0, stamp = 0;
    int lastPlacement = 0, siege = -1, lastContact = 0, retry = -1;
    double lastX = 1, lastY = 0, velX = 0, velY = 0;
    static constexpr int horizon = 5;
    vector<Node> nodes;
    vector<int> roots;
    array<int, horizon+1> ends{};
    vector<int> queued, visited;
    int generation = 0;
    struct Plan {
        Action action;
        int probe = 0;
        vector<std::pair<int,std::unique_ptr<Plan>>> branches;
    };
    std::unique_ptr<Plan> forced;
    std::unordered_map<uint64_t,int> failed;
    int effort = 0, totalEffort = 0;
    int district = -1, renew = 0;
    vector<int> blueprint;
    int cutCenter=-1, cutTurn=0, cutAttempts=0;
    vector<int> cut;
    uint32_t randomState = 7326411;

    uint32_t draw() {
        randomState ^= randomState << 13;
        randomState ^= randomState >> 17;
        return randomState ^= randomState << 5;
    }
    int component(int p,int axis) {
        return axis==0 ? cx(p) : axis==1 ? cy(p) : cz(p);
    }
    // A jump changes each cube coordinate by at most one. To separate the
    // prime network at a coordinate level it suffices to cover every prime
    // edge across that level. Pick either endpoint of each edge, retaining
    // compatibility of the entire cut. Recompute on the observed side.
    void designCut(int center) {
        cut.clear();cutCenter=center;cutTurn=turn;++cutAttempts;
        vector<int> area;
        int r=13;
        auto addPrime=[&](int p) {
            if(!board[p].occupied && distance(p,center)<=r && board.prime(p))
                append(area,p);
        };
        for(auto h:belief) {
            addPrime(h.p);
            if(!board.prime(h.p)) board.moves(h.p,addPrime);
        }
        for(size_t i=0;i<area.size();++i) board.moves(area[i],addPrime);
        if(area.size()<2) return;
        double best=-1e10;
        vector<int> taken;
        for(int axis=0;axis<3;++axis) for(int offset=-3;offset<=2;++offset) {
            int level=component(center,axis)+offset;
            vector<std::pair<int,int>> edges;
            int lo=0,hi=0;
            for(int p:area) {
                if(component(p,axis)<=level) ++lo; else ++hi;
                if(component(p,axis)!=level) continue;
                board.moves(p,[&](int q){
                    if(component(q,axis)==level+1 && board.prime(q) && distance(q,center)<=r)
                        edges.emplace_back(p,q);
                });
            }
            if(edges.empty() || edges.size()>32) continue;
            int effortLeft=190;
            auto build=[&](auto&& self)->void {
                if(--effortLeft<0 || taken.size()>15) return;
                int a=-1,b=-1;
                for(auto [p,q]:edges) {
                    if(board[p].occupied || board[q].occupied) continue;
                    if(!board.legal(p) && !board.legal(q)) return;
                    if(a<0 || !board.legal(p) || !board.legal(q)) {
                        a=p;b=q;
                        if(!board.legal(p) || !board.legal(q)) break;
                    }
                }
                if(a<0) {
                    double cost=0;
                    for(int q:taken) cost+=0.9+0.07*distance(q,center)-0.13*std::min(5.0,heat(q));
                    double balance=2.0*std::min(lo,hi)/area.size();
                    double v=(1.0+2.5*balance)/(cost+0.2) - .015*std::abs(offset+.5);
                    if(v>best){best=v;cut=taken;}
                    return;
                }
                if(distance(a,center)>distance(b,center)) std::swap(a,b);
                for(int q:{a,b}) if(board.legal(q)) {
                    auto before=board.unbannedAround(q);
                    board.mark(q,1);
                    if(board.geometryCost(q,before)<1) {
                        taken.push_back(q);self(self);taken.pop_back();
                    }
                    board.mark(q,-1);
                }
            };
            build(build);
        }
    }
    int primeTarget() {
        int c=belief.front().p;
        if (cutAttempts>=140) return -1;
        if(cutCenter<0 || distance(c,cutCenter)>8 || (cut.empty() && turn-cutTurn>=2))
            designCut(c);
        if(cut.empty()) return -1;
        double best=-1e100;int target=-1;
        for(int p:cut) {
            if(!board.legal(p)) continue;
            double chance=0;
            for(auto h:belief) if(h.p==p) chance+=h.weight;
            if(chance>0.95) continue;
            double v=2*heat(p)-distance(p,c)-3*chance;
            if(board[p].stamp==stamp) v+=2*nodes[board[p].index].proposal;
            if(v>best) {best=v;target=p;}
        }
        return target;
    }

    Action evict() {
        if(turn-lastPlacement<13 || bank<2) return {};
        vector<int> hot;
        for(auto h:belief) {
            append(hot,h.p);
            board.moves(h.p,[&](int q){append(hot,q);});
        }
        std::sort(hot.begin(),hot.end(),[&](int p,int q){return heat(p)>heat(q);});
        for(int p:hot) {
            if(heat(p)<1.1) break;
            if(board.legal(p) && std::none_of(belief.begin(),belief.end(),[&](auto h){return h.p==p;}))
                return {1,{p,0}};
        }
        return {};
    }

    static void append(vector<int>& v,int p) {
        if (std::find(v.begin(),v.end(),p)==v.end()) v.push_back(p);
    }
    bool closeAll(const vector<int>& states, int budget, Action& a) {
        vector<int> out;
        for (int p : states) {
            if (board.degree(p)>budget) return false;
            board.moves(p,[&](int q){append(out,q);});
            if (int(out.size())>budget) return false;
        }
        if (out.size() && !board.legal(out[0])) return false;
        if (out.size()==2 && !board.compatible(out[0],out[1])) return false;
        a.k=int(out.size());
        for (int i=0;i<a.k;++i) a.p[i]=out[i];
        return true;
    }
    struct Line { Action action; float rank; };
    std::unique_ptr<Plan> prove(vector<int> states, int money, int depth) {
        if (effort <= 0) return {};
        Action finish;
        if (closeAll(states,money/2,finish)) {
            auto p=std::make_unique<Plan>();
            p->action=finish; p->probe=states.front();
            return p;
        }
        if (depth<=1 || states.size()>5) return {};
        uint64_t key=board.signature ^ Board::mix(money+17);
        for (int p:states) key ^= Board::mix(p+uint64_t(1ULL<<32));
        auto known=failed.find(key);
        if (known!=failed.end() && known->second>=depth) return {};
        vector<int> exits;
        for (int p:states) board.moves(p,[&](int q){append(exits,q);});
        int primeEscapes=0;
        for (int q:exits) if (board.prime(q) && board.degree(q)>=6) ++primeEscapes;
        if (primeEscapes>2+money/2 || (primeEscapes>money/2 && depth<=3)) return {};
        vector<int> targets;
        for (int q:exits) if (board.legal(q) && std::find(states.begin(),states.end(),q)==states.end())
            targets.push_back(q);
        // Also try preparing the exits of a nearby ordinary landing when
        // already close to a pocket. Never assume a guessed move occurred.
        if (states.size()==1 && depth>=3 && exits.size()<=3) for (int q:exits)
            if (!board.prime(q)) board.moves(q,[&](int v){
                if (v!=states[0] && board.legal(v)) append(targets,v);
            });
        vector<Line> lines;
        auto assess=[&](Action a) {
            --effort; ++totalEffort;
            for(int j=0;j<a.k;j++) board.mark(a.p[j],1);
            int cash=std::min(4,money-2*a.k+1);
            int hard=0; float worst=0, sum=0;
            for (int q:exits) if (!a.contains(q)) {
                int cost=board.finish(q);
                if (cost<=cash/2) continue;
                ++hard;
                float risk=float(board.degree(q));
                if (board.prime(q)) risk+=2;
                if (board[q].forbidden) risk+=0.6f;
                worst=std::max(worst,risk);
                sum+=risk;
            }
            for(int j=a.k-1;j>=0;j--) board.mark(a.p[j],-1);
            if (hard && (depth==2 || (worst>7 && depth<=3))) return;
            lines.push_back({a,hard*3.f+worst+.2f*sum+0.25f*a.k});
        };
        assess({});
        if (money>=2) for(int p:targets) assess({1,{p,0}});
        if (money==4) for(size_t i=0;i<targets.size();++i) for(size_t j=0;j<i;++j)
            if (board.compatible(targets[i],targets[j])) assess({2,{targets[i],targets[j]}});
        std::sort(lines.begin(),lines.end(),[](auto a,auto b){return a.rank<b.rank;});
        int limit=std::min<int>(lines.size(),depth>=4?12:25);
        for (int k=0;k<limit && effort>0;++k) {
            Action a=lines[k].action;
            for(int j=0;j<a.k;j++) board.mark(a.p[j],1);
            int cash=std::min(4,money-2*a.k+1);
            vector<Event> events;
            for(int p:states) board.moves(p,[&](int q){
                events.push_back({q,int(board.prime(p)),1.0,board.finish(q)<=cash/2});
            });
            if (events.empty()) {
                for(int j=a.k-1;j>=0;j--) board.mark(a.p[j],-1);
                auto plan=std::make_unique<Plan>();
                plan->action=a; plan->probe=states[0];
                return plan;
            }
            for(auto& e:events) e.weight/=events.size();
            int probe=chooseProbe(events);
            vector<std::pair<int,vector<int>>> groups;
            for(auto e:events) {
                int code=2*distance(probe,e.p)+e.channel;
                auto it=std::find_if(groups.begin(),groups.end(),[&](const auto& g){return g.first==code;});
                if(it==groups.end()) groups.push_back({code,{e.p}});
                else append(it->second,e.p);
            }
            auto priority=[&](auto& g) {
                int risk=int(g.second.size());
                for(int p:g.second) risk=std::max(risk,board.finish(p)>cash/2?board.degree(p)+5:0);
                return risk;
            };
            std::sort(groups.begin(),groups.end(),[&](auto& x,auto& y){return priority(x)>priority(y);});
            auto plan=std::make_unique<Plan>();
            plan->action=a; plan->probe=probe;
            bool ok=true;
            for(auto& g:groups) {
                auto child=prove(g.second,cash,depth-1);
                if(!child) {ok=false;break;}
                plan->branches.emplace_back(g.first,std::move(child));
            }
            for(int j=a.k-1;j>=0;j--) board.mark(a.p[j],-1);
            if(ok) return plan;
        }
        if (effort>0) {
            if(failed.size()>65000) failed.clear();
            failed[key]=depth;
        }
        return {};
    }

    void seekTactic() {
        if (forced || turn<5 || totalEffort>950000 || belief.size()>4) return;
        vector<int> states;
        int degree=0;
        for(auto h:belief) { states.push_back(h.p); degree=std::max(degree,board.degree(h.p)); }
        if (degree>4 && turn-lastPlacement<8) return;
        if (turn>180 && turn%3 && turn-lastPlacement<8) return;
        bool camped=turn-lastPlacement>=8;
        effort=camped?2500:420;
        for(int d=2;d<=(camped?8:5) && effort>0;d++) {
            forced=prove(states,bank,d);
            if(forced) break;
        }
    }

    // Construct a compatible set of placements for a whole neighborhood
    // before using any of them. A cycle can be broken by blocking one endpoint
    // or by reserving the last two exits of an ordinary endpoint for capture.
    struct Edge { int a,b; double weight; };
    void designDistrict(int center) {
        district=center;
        renew=turn;
        blueprint.clear();
        vector<Edge> edges;
        constexpr int radius=6;
        for(int x=cx(center)-4;x<=cx(center)+4;++x)
            for(int y=cy(center)-4;y<=cy(center)+4;++y)
                for(int bit=0;bit<2;++bit) {
                    int p=cellId(x,y,bit), d=distance(p,center);
                    if(d>radius || board[p].occupied || board.finish(p)<=2) continue;
                    board.moves(p,[&](int q){
                        if(distance(q,center)>radius || board.finish(q)<=2) return;
                        if(p>=q && (distance(p,q)==1 || board.prime(q))) return;
                        double priority=15.0/(3+d) + 3*std::min(4.0,heat(p)+heat(q));
                        if(board.prime(p) && board.prime(q)) priority*=1.8;
                        edges.push_back({p,q,priority});
                    });
                }
        if(edges.empty()) return;
        vector<int> sites,reserved,order(edges.size());
        vector<double> key(edges.size());
        double best=-1e100;
        for(int trial=0;trial<22;++trial) {
            for(size_t j=0;j<edges.size();++j) {
                order[j]=int(j);
                key[j]=edges[j].weight*(0.48+1.7*(draw()/4294967296.0));
            }
            std::sort(order.begin(),order.end(),[&](int i,int j){return key[i]>key[j];});
            sites.clear(); reserved.clear();
            for(int id:order) {
                auto [p,q,weight]=edges[id];
                if(board[p].occupied || board[q].occupied || board.finish(p)<=2 || board.finish(q)<=2) continue;
                vector<int> offers;
                for(int a:{p,q}) {
                    append(offers,a);
                    if(!board.prime(a)) for(int v:adjacent(a)) append(offers,v);
                }
                int pick=-1;
                double value=-1e100;
                for(int v:offers) {
                    if(!board.legal(v)) continue;
                    auto before=board.unbannedAround(v);
                    board.mark(v,1);
                    double loss=board.geometryCost(v,before);
                    bool ok=loss<1 && (v==p || v==q || board.finish(p)<=2 || board.finish(q)<=2);
                    if(ok) for(int r:reserved) if(!board[r].occupied && board.finish(r)>2) {
                        ok=false;break;
                    }
                    if(ok) {
                        double benefit=board.prime(v)?1.6:0.2;
                        benefit+=heat(v)*0.6-29*loss+(draw()/4294967296.0)*4;
                        for(int n:adjacent(v)) {
                            if(!board[n].occupied && board.finish(n)<=2) benefit+=1;
                        }
                        if(benefit>value) {value=benefit;pick=v;}
                    }
                    board.mark(v,-1);
                }
                if(pick>=0) {
                    sites.push_back(pick);board.mark(pick,1);
                    for(int a:{p,q}) if(!board[a].occupied && board.finish(a)<=2) append(reserved,a);
                }
            }
            double score=-0.12*sites.size();
            for(auto [p,q,w]:edges)
                if(board[p].occupied || board[q].occupied || board.finish(p)<=2 || board.finish(q)<=2) score+=w;
            if(score>best) {best=score;blueprint=sites;}
            for(int j=int(sites.size())-1;j>=0;--j) board.mark(sites[j],-1);
        }
    }

    int districtTarget() {
        int center=belief.front().p;
        for(auto h:belief) if(heat(h.p)>heat(center)) center=h.p;
        if(district<0 || distance(district,center)>5 ||
            (blueprint.empty() && turn-renew>6))
            designDistrict(center);
        int selected=-1;
        double best=-1e100;
        for(int p:blueprint) {
            if(board[p].occupied || !board.legal(p)) continue;
            double occupiedProbability=0;
            for(auto h:belief) if(p==h.p) occupiedProbability=h.weight;
            if(occupiedProbability>0.95) continue;
            double value=2.5*heat(p)-0.8*distance(p,center)+(board.prime(p)?1.5:0);
            if(board[p].stamp==stamp && board[p].index<int(nodes.size()))
                value+=3*nodes[board[p].index].proposal;
            value-=4*occupiedProbability;
            if(value>best) {best=value;selected=p;}
        }
        return selected;
    }

    double heat(int p) {
        auto& c = board[p];
        return c.visits * 36.0 / (36.0 + turn - c.lastSeen);
    }

    bool safeShot(Action a) {
        bool safe = true;
        for (int j = 0; j < a.k; ++j) {
            auto before = board.unbannedAround(a.p[j]);
            board.mark(a.p[j], 1);
            if (board.geometryCost(a.p[j], before) >= 1) safe = false;
        }
        for (int j = a.k-1; j >= 0; --j) board.mark(a.p[j], -1);
        return safe;
    }

    // Some cells cannot be occupied after two aligned placements. A second
    // way of eliminating a repeatedly visited cell is to reserve its entire
    // set of exits. Check the whole reservation before committing to it.
    bool ring(int p, vector<int>& open) {
        open.clear();
        board.moves(p,[&](int q){ open.push_back(q); });
        int n = 0;
        for (int q : open) {
            if (!board.legal(q)) break;
            board.mark(q, 1);
            ++n;
        }
        for (int i = n-1; i >= 0; --i) board.mark(open[i], -1);
        return n == int(open.size());
    }

    double moveWeight(int p, int q) {
        int deg = board.degree(q);
        double progress = velX * (cx(q)-cx(p)) + velY * (cy(q)-cy(p))
                        - (velX+velY) * (cz(q)-cz(p));
        double w = std::clamp(1.0 + 0.85 * progress, 0.22, 2.5);
        w *= board.prime(q) ? 5.2 : 1.0;
        if (deg < 3) w *= deg == 2 ? 0.72 : 0.14;
        if (turn - board[q].lastSeen < 4) w *= 0.75;
        return w;
    }

    int registerNode(int p, int depth) {
        Cell& c = board[p];
        if (c.stamp == stamp) return c.index;
        c.stamp = stamp;
        c.index = int(nodes.size());
        nodes.push_back({p, depth, 0, board.prime(p)});
        return c.index;
    }
    void buildGraph() {
        ++stamp;
        nodes.clear();
        roots.clear();
        for (auto h : belief) roots.push_back(registerNode(h.p, 0));
        size_t it = 0;
        for (int depth = 0; depth <= horizon; ++depth) {
            ends[depth] = int(nodes.size());
            if (depth == horizon) break;
            for (; it < size_t(ends[depth]); ++it) {
                int p = nodes[it].p;
                board.moves(p, [&](int q) {
                    int id = registerNode(q, depth + 1);
                    auto& n = nodes[it];
                    n.next[n.degree] = id;
                    n.weights[n.degree++] = float(moveWeight(p, q));
                });
            }
        }
        // Predict visits using only observations and legal transitions. A
        // preparatory trap may intercept a prime, or cover a future exit.
        vector<double> mass(nodes.size()), next(nodes.size());
        for (size_t i = 0; i < roots.size(); ++i) mass[roots[i]] = belief[i].weight;
        for (int h = 1; h <= horizon; ++h) {
            std::fill(next.begin(), next.end(), 0);
            for (int i = 0; i < ends[h-1]; ++i) {
                const auto& n = nodes[i];
                if (mass[i] < 1e-9 || !n.degree) continue;
                double sum = 0;
                for (int j = 0; j < n.degree; ++j) sum += n.weights[j];
                for (int j = 0; j < n.degree; ++j)
                    next[n.next[j]] += mass[i] * (0.8 * n.weights[j] / sum + 0.2 / n.degree);
            }
            for (int i = 0; i < ends[h]; ++i) if (next[i] > 0) {
                auto& n = nodes[i];
                n.traffic += next[i];
                n.proposal += next[i] * (n.prime ? 2.9 : 0.25) / std::sqrt(double(h));
                if (!n.prime && board.degree(n.p) == 3) {
                    for (int q : adjacent(n.p)) if (board[q].stamp == stamp)
                        nodes[board[q].index].proposal += next[i] * (h == 1 ? 0.45 : 1.7) / h;
                }
            }
            mass.swap(next);
        }
    }

    // Until the bucket refills, consider every legal escape and the earliest
    // turn on which all exits can be bought together. Mix a worst-response
    // estimate with transition weights to value both forks and forced lines.
    double evaluate(int spent) {
        int count = int(nodes.size());
        vector<float> now(count), later(count);
        vector<unsigned char> cost(count);
        for (int i = 0; i < count; ++i) {
            auto& n = nodes[i];
            cost[i] = static_cast<unsigned char>(board.finish(n.p));
            later[i] = cost[i] <= std::min(4, bank-2*spent+horizon)/2 ? 1.f : (n.prime ? 0.011f : 0.065f);
        }
        for (int h = horizon-1; h >= 0; --h) {
            int credits = std::min(4, bank-2*spent+h)/2;
            for (int i = 0; i < ends[h]; ++i) {
                const auto& n = nodes[i];
                if (h && cost[i] <= credits) { now[i] = 1; continue; }
                double weighted = 0, sum = 0, least = 1;
                int exits = 0;
                for (int j = 0; j < n.degree; ++j) {
                    int v = n.next[j];
                    if (board[nodes[v].p].occupied) continue;
                    double w = n.weights[j];
                    weighted += w * later[v];
                    sum += w;
                    least = std::min<double>(least, later[v]);
                    ++exits;
                }
                if (!exits) { now[i] = 1; continue; }
                double value = 0.64 * weighted/sum + 0.36 * least;
                double pressure = (n.prime ? 0.0022 : 0.009) + 0.008 / exits;
                now[i] = float(value + (1-value) * pressure);
            }
            later.swap(now);
        }
        double sum = 0, least = 1;
        for (size_t i = 0; i < roots.size(); ++i) {
            double v = later[roots[i]];
            sum += belief[i].weight * v;
            least = std::min(least, v);
        }
        return 0.85 * sum + 0.15 * least;
    }

    struct Escape { int territory = 0; bool outside = false, refuge = false; };
    Escape escape(int spent, bool findRefuge) {
        Escape e;
        ++generation;
        visited.resize(nodes.size());
        queued.clear();
        auto add = [&](int v, int budget) {
            if (visited[v] == generation || board[nodes[v].p].occupied ||
                board.finish(nodes[v].p) <= budget) return;
            visited[v] = generation;
            queued.push_back(v);
        };
        // At rate 1/2 the first step after a single placement has a smaller
        // closing budget. Those extra escapes remain in the reachability test.
        for (int r : roots) for (int j = 0; j < nodes[r].degree; ++j)
            add(nodes[r].next[j], std::min(4,bank-2*spent+1)/2);
        size_t layerEnd = queued.size();
        int h = 1;
        for (size_t i = 0; i < queued.size(); ++i) {
            if (i == layerEnd) { ++h; layerEnd = queued.size(); }
            const auto& n = nodes[queued[i]];
            ++e.territory;
            if (findRefuge && board.refuge(n.p)) e.refuge = true;
            if (n.depth == horizon) { e.outside = true; continue; }
            int budget = std::min(4,bank-2*spent+h+1)/2;
            for (int j = 0; j < n.degree; ++j) add(n.next[j],budget);
        }
        return e;
    }

    Action choose() {
        Action bestShot;
        double bestMass = 0;
        for (auto h : belief) {
            array<int, 2> out{};
            int k = board.finish(h.p, &out);
            if (k > bank/2 || (k==0 && belief.size()>1)) continue;
            double mass = h.weight / (1 + 0.08*k);
            if (mass > bestMass && (belief.size() == 1 || safeShot({k,out}))) {
                bestMass = mass; bestShot = {k, out};
            }
        }
        if (bestMass > 0) return bestShot;
        if (retry>=0 && bank>=2 && board.legal(retry) &&
            std::none_of(belief.begin(),belief.end(),[&](auto h){return h.p==retry;}))
            return {1,{retry,0}};
        Action eviction=evict();
        if(eviction.k) return eviction;
        if (bank==3 && district>=0) {
            for (int p:blueprint) if (heat(p)>2.0 && board.legal(p) &&
                std::none_of(belief.begin(),belief.end(),[&](auto h){return h.p==p;}))
                return {1,{p,0}};
        }
        if (bank < 4) return {};
        buildGraph();
        if(distance(belief[0].p,cellId(1,0,0))<27) {
            int p=primeTarget();
            if(p>=0) return {1,{p,0}};
        }
        // Dense clusters near the origin give prime-seeking rabbits many
        // short cycles. Jointly plan their removal while these exits are
        // still available. Use the same treatment if a later chase stalls.
        if (distance(belief[0].p,cellId(1,0,0))<28 || heat(belief[0].p)>2.6) {
            int p=districtTarget();
            if(p>=0) return {1,{p,0}};
        }
        bool stale = turn-lastPlacement >= 7;
        int rootOnly = belief.size() == 1 ? belief[0].p : -1;
        if (siege >= 0 && board[siege].stamp == stamp && nodes[board[siege].index].depth <= 2)
            lastContact = turn;
        if (turn-lastContact > 8) siege = -1;
        vector<int> exits;
        if (siege < 0) {
            double hottest = 2.7;
            for (const auto& n : nodes) {
                if (n.depth > 2) break;
                double v = heat(n.p);
                if (v > hottest && !board[n.p].occupied && ring(n.p,exits) && exits.size() > 2) {
                    hottest = v;
                    siege = n.p;
                    lastContact = turn;
                }
            }
        }
        if (siege >= 0 && (!ring(siege,exits) || exits.size() <= 2)) siege = -1;
        vector<int> options;
        for (int i = 0; i < int(nodes.size()); ++i) {
            auto& n = nodes[i];
            if (n.p == rootOnly || !board.legal(n.p)) continue;
            n.proposal += std::min(10.0,heat(n.p)) * 0.9;
            if (siege == n.p) n.proposal += 15;
            if (siege >= 0 && std::find(exits.begin(),exits.end(),n.p) != exits.end()) n.proposal += 5;
            if (n.proposal > 0) options.push_back(i);
        }
        int limit = std::min<int>(stale ? 65 : 24, options.size());
        std::partial_sort(options.begin(), options.begin()+limit, options.end(),
            [&](int i, int j) { return nodes[i].proposal > nodes[j].proposal; });
        Escape original = escape(0,false);
        auto territorialValue = [&](Escape e) {
            if (!e.territory) return 4.0;
            if (!e.outside) return 1.55 + 1.4/(1+0.22*e.territory);
            return 0.32*(1.0-double(e.territory)/nodes.size());
        };
        double bestValue = evaluate(0) + territorialValue(original) - (stale ? 0.32 : 0);
        Action best;
        for (int k = 0; k < limit; ++k) {
            const auto& n = nodes[options[k]];
            auto before = board.unbannedAround(n.p);
            board.mark(n.p, 1);
            double penalty = board.geometryCost(n.p, before);
            Escape e = escape(1,penalty >= 1);
            if (!e.refuge) {
                double progress = std::min(15.0, n.proposal) * 0.052 + 0.015;
                if (n.depth == 0) progress *= 0.80;
                if (penalty >= 1) penalty = e.outside ? 0.65 : 0.04;
                double score = evaluate(1) + territorialValue(e) + progress - 2.5*penalty;
                if (score > bestValue) { bestValue = score; best = {1, {n.p, 0}}; }
            }
            board.mark(n.p, -1);
        }
        return best;
    }

    struct Event {
        int p, channel;
        double weight;
        bool kill;
    };
    vector<Event> outcomes(Action a) {
        vector<Event> events;
        for (int j = 0; j < a.k; ++j) board.mark(a.p[j], 1);
        for (auto h : belief) {
            int bounce = 0;
            for (int j = 0; j < a.k; ++j) if (a.p[j] == h.p) bounce = j+1;
            if (bounce) board.mark(h.p, -1);
            int channel = 2*bounce + int(board.prime(h.p));
            array<int, 9> out;
            array<double, 9> weights;
            int k = 0;
            double sum = 0;
            board.moves(h.p, [&](int p) {
                out[k] = p;
                weights[k] = moveWeight(h.p, p);
                sum += weights[k++];
            });
            for (int j = 0; j < k; ++j) {
                bool kill = board.finish(out[j]) <= std::min(4, bank-2*a.k+1)/2;
                events.push_back({out[j], channel, h.weight*(0.75*weights[j]/sum + 0.25/k), kill});
            }
            if (bounce) board.mark(h.p, 1);
        }
        for (int j = a.k-1; j >= 0; --j) board.mark(a.p[j], -1);
        std::sort(events.begin(), events.end(), [](auto& x, auto& y) {
            return x.channel != y.channel ? x.channel < y.channel : x.p < y.p;
        });
        size_t used = 0;
        for (auto e : events) {
            if (used && events[used-1].p == e.p && events[used-1].channel == e.channel)
                events[used-1].weight += e.weight;
            else events[used++] = e;
        }
        events.resize(used);
        return events;
    }

    int chooseProbe(const vector<Event>& events) {
        if (events.empty()) return belief[0].p;
        int first = events.front().p;
        int xmin = cx(first), xmax = xmin, ymin = cy(first), ymax = ymin;
        int diameter = 0;
        for (auto e : events) {
            xmin = std::min(xmin, cx(e.p)); xmax = std::max(xmax, cx(e.p));
            ymin = std::min(ymin, cy(e.p)); ymax = std::max(ymax, cy(e.p));
            diameter = std::max(diameter, distance(first, e.p));
        }
        int range = 2*diameter+1;
        struct Group { int count = 0; double sum = 0, kill = 0, bestKill = 0; };
        vector<Group> bins(6*range);
        vector<int> used;
        int answer = first;
        double best = std::numeric_limits<double>::infinity();
        auto tryProbe = [&](int s) {
            int base = distance(s, first) - diameter;
            for (auto e : events) {
                int idx = e.channel*range + distance(s,e.p)-base;
                Group& b = bins[idx];
                if (!b.count++) used.push_back(idx);
                b.sum += e.weight;
                if (e.kill) { b.kill += e.weight; b.bestKill = std::max(b.bestKill,e.weight); }
            }
            double v = 0;
            int biggest = 0;
            for (int idx : used) {
                Group& b = bins[idx];
                biggest = std::max(biggest,b.count);
                v += b.sum*(b.count-1) + 0.025*b.count*(b.count-1);
                if (b.count > 1) v += 6.0*b.kill + 2.0*(b.kill-b.bestKill);
                b = {};
            }
            v += 0.32 * biggest;
            if (v < best) { best = v; answer = s; }
            used.clear();
        };
        int step = std::max(1, std::max(xmax-xmin, ymax-ymin)/12);
        for (int x = xmin-1; x <= xmax+1; x += step)
            for (int y = ymin-1; y <= ymax+1; y += step)
                for (int bit = 0; bit < 2; ++bit) tryProbe(cellId(x,y,bit));
        for (auto e : events) if (e.kill) tryProbe(e.p);
        return answer;
    }

public:
    void play() {
        std::cout << "1 2\n" << std::flush;
        for (turn = 1; turn <= 5000; ++turn) {
            bank = std::min(4, bank+1);
            seekTactic();
            Action action = forced ? forced->action : choose();
            vector<Event> events = outcomes(action);
            int probe = forced ? forced->probe : chooseProbe(events);
            std::cout << action.k;
            for (int j = 0; j < action.k; ++j) outputCell(action.p[j]);
            outputCell(probe);
            std::cout << '\n' << std::flush;
            int status, dist, flash, bounce;
            if (!(std::cin >> status >> dist >> flash >> bounce) || status) return;
            retry=bounce ? action.p[bounce-1] : -1;
            if(forced) {
                std::unique_ptr<Plan> next;
                for(auto& [code,child]:forced->branches)
                    if(!bounce && code==2*dist+flash) { next=std::move(child); break; }
                forced=std::move(next);
            }
            bank -= 2*action.k;
            for (int j = 0; j < action.k; ++j) if (j+1 != bounce) {
                board.mark(action.p[j], 1);
                lastPlacement = turn;
                if (action.p[j] == siege) siege = -1;
                auto found=std::find(blueprint.begin(),blueprint.end(),action.p[j]);
                if(found!=blueprint.end()) blueprint.erase(found);
                else {blueprint.clear();district=-1;}
                auto part=std::find(cut.begin(),cut.end(),action.p[j]);
                if(part!=cut.end()) cut.erase(part);
                else {cut.clear();cutCenter=-1;}
            }
            belief.clear();
            double sum = 0, x = 0, y = 0;
            for (auto e : events) if (e.channel == 2*bounce+flash && distance(e.p,probe) == dist) {
                belief.push_back({e.p, e.weight});
                sum += e.weight;
            }
            if (belief.empty()) return;
            for (auto& h : belief) {
                h.weight = 0.8*h.weight/sum + 0.2/belief.size();
                x += h.weight * cx(h.p); y += h.weight * cy(h.p);
                board[h.p].visits = float(heat(h.p)+h.weight);
                board[h.p].lastSeen = turn;
            }
            velX = 0.70*velX + 0.30*(x-lastX);
            velY = 0.70*velY + 0.30*(y-lastY);
            lastX = x; lastY = y;
        }
    }
};
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    rabbit::Hunter hunter;
    hunter.play();
}
