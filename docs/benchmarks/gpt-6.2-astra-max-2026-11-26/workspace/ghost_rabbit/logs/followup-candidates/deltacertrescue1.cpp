#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <unordered_map>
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
    uint64_t checkBoard = ~uint64_t(0);
    bool checkResult = false;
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
    bool canCloseStar(int p) {
        array<int,9> open;
        int n=0;
        for(int q:adjacent(p)) if(!(*this)[q].occupied) open[n++]=q;
        if(prime(p)) for(int d:two) {
            int q=p+d;
            if(!(*this)[q].occupied && prime(q)) open[n++]=q;
        }
        int done=0;
        for(;done<n;++done) {
            if(!legal(open[done])) break;
            mark(open[done],1);
        }
        bool ok=done==n;
        while(done) mark(open[--done],-1);
        return ok;
    }
    // A banned center and mutually reachable exits that cannot be blocked
    // together are already an immortal refuge, even if each exit is legal
    // on its own. Only centers within six graph steps can be affected.
    bool allowsSetup(int p) {
        auto& cached=(*this)[p];
        if(cached.checkBoard==signature) return cached.checkResult;
        uint64_t old=signature;
        mark(p,1);
        array<int,98> vulnerable{};
        int n=0;
        for(int x=cx(p)-3;x<=cx(p)+3;++x)
            for(int y=cy(p)-3;y<=cy(p)+3;++y)for(int bit:{0,1}) {
                int h=cellId(x,y,bit);
                if((*this)[h].forbidden && !(*this)[h].occupied && distance(h,p)<=6 && !canCloseStar(h))
                    vulnerable[n++]=h;
            }
        mark(p,-1);
        bool ok=true;
        for(int i=0;i<n;++i) {
            int h=vulnerable[i];
            if(!(*this)[h].forbidden || canCloseStar(h)){ok=false;break;}
        }
        cached.checkBoard=old;cached.checkResult=ok;
        return ok;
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

class Hunter {
    Board board;
    Belief belief{{cellId(1, 0, 0), 1.0}};
    int turn = 0, bank = 0, stamp = 0;
    int lastPlacement = 0, siege = -1, lastContact = 0;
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
    int lockedTarget=-1, retry=-1, lastNear=0, lastDesign=-10;
    vector<int> prepared, watch;
    int layer=-1, hole=0, whiteHole=0;
    bool confined=false;
    vector<int> cleanup;
    std::unordered_map<uint64_t,int> checkedPocket;
    int pocketWork=0, campaign=-1, campaignSeen=0, stake=-1, stakeUntil=0;
    vector<int> campaignExits;
    vector<int> room, roomWall, roomCover;
    int lastRoomSearch=-20, roomAttempts=0, roomContact=0, gateSince=0;
    int lastRescue=-30;
    double roomValue=0;

    static bool has(const vector<int>& points,int p) {
        return std::find(points.begin(),points.end(),p)!=points.end();
    }
    int rescueSearch=0,rescueWork=0,rescueSerial=0;
    vector<int> reserveGuards;
    int evictionTarget=-1,guardContact=0;
    struct RouteMark {int serial,parent,depth;};
    std::unordered_map<int,RouteMark> routes;
    struct Landscape { vector<int> witness;int depth=20,volume=0,primeReach=0;double quality=0; };
    Landscape inspectEscape(bool primeOnly,int spent) {
        Landscape out;
        ++rescueSerial;
        vector<int> q;
        auto insert=[&](int p,int from,int d) {
            if(primeOnly && !board.prime(p))return;
            if(board.finish(p)<=std::min(4,4-2*spent+d)/2)return;
            auto& m=routes[p];
            if(m.serial==rescueSerial)return;
            m={rescueSerial,from,d};q.push_back(p);
        };
        for(auto h:belief)board.moves(h.p,[&](int p){insert(p,-1,1);});
        for(size_t i=0;i<q.size();++i) {
            int p=q[i],d=routes[p].depth;
            bool prime=board.prime(p);
            ++out.volume;out.primeReach+=prime;
            if(board.refuge(p)) {
                out.depth=d;
                for(int x=p;x!=-1;x=routes[x].parent)out.witness.push_back(x);
                break;
            }
            int links=0;
            board.moves(p,[&](int v){
                links+=board.prime(v);
                if(d<8 && q.size()<330)insert(v,p,d+1);
            });
            if(prime)out.quality=std::max(out.quality,
                links+.17*board.degree(p)-.18*distance(p,cellId(1,0,0))-.25*d);
        }
        return out;
    }
    vector<int> rescuePlan;
    double rescueBest=0;
    void guardRoutes(vector<int>& set,double pressure,int& fuel) {
        if(--fuel<0 || ++rescueWork>26000)return;
        auto full=inspectEscape(false,std::min<int>(2,set.size()));
        if(full.witness.empty() || set.size()==4) {
            auto fast=inspectEscape(true,std::min<int>(2,set.size()));
            if(!fast.witness.empty() && fast.depth<=3)return;
            double v=pressure+.52*std::min(10,full.depth)+.45*std::min(10,fast.depth)
                -1.25*fast.quality-.78*std::log1p(double(fast.volume))-
                .24*std::log1p(double(full.volume))-.64*set.size();
            if(v>rescueBest) {rescueBest=v;rescuePlan=set;}
            return;
        }
        bool branched=false;
        for(int p:full.witness)if(board.legal(p)) {
            bool at=false;for(auto h:belief)at|=h.p==p;
            if(at)continue;
            board.mark(p,1);set.push_back(p);
            guardRoutes(set,pressure,fuel);
            set.pop_back();board.mark(p,-1);branched=true;
            if(fuel<=0)break;
        }
        if(!branched && full.depth>=2) {
            auto fast=inspectEscape(true,1);
            if(fast.witness.empty()) {
                double v=pressure-5+.6*full.depth-1.35*fast.quality-.8*std::log1p(double(fast.volume))-set.size();
                if(v>rescueBest){rescueBest=v;rescuePlan=set;}
            }
        }
    }
    Action guardedEviction() {
        if(bank!=4 || turn<650 || rescueWork>26000)return {};
        if(evictionTarget>=0) {
            bool near=false;
            for(auto h:belief)near|=distance(h.p,evictionTarget)<=4;
            if(near)guardContact=turn;
            if(!board.legal(evictionTarget) || turn-guardContact>8)evictionTarget=-1;
            else {
                for(int p:reserveGuards)if(!board[p].occupied) {
                    if(!board.legal(p)){evictionTarget=-1;break;}
                    return {1,{p,0}};
                }
                if(evictionTarget>=0) {
                    for(auto h:belief)if(h.p==evictionTarget && h.weight>.85)return {};
                    int p=evictionTarget;evictionTarget=-1;return {1,{p,0}};
                }
            }
        }
        if(turn-lastPlacement<22 || turn-rescueSearch<12)return {};
        rescueSearch=turn;
        vector<int> hot;
        for(auto h:belief) {
            append(hot,h.p);
            board.moves(h.p,[&](int p){append(hot,p);});
        }
        std::sort(hot.begin(),hot.end(),[&](int p,int q){return heat(p)>heat(q);});
        rescueBest=-1e90;rescuePlan.clear();
        for(int p:hot) {
            if(heat(p)<1.7)break;
            if(!board.legal(p))continue;
            bool at=false;for(auto h:belief)at|=h.p==p;
            if(at)continue;
            double value=std::min(8.,heat(p))*.42+.48*board.prime(p);
            vector<int> set{p};
            board.mark(p,1);int fuel=60;guardRoutes(set,value,fuel);board.mark(p,-1);
        }
        if(rescuePlan.empty())return {};
        evictionTarget=rescuePlan[0];guardContact=turn;
        reserveGuards.assign(rescuePlan.rbegin(),rescuePlan.rend()-1);
        room.clear();campaign=-1;lockedTarget=-1;prepared.clear();stake=-1;
        if(reserveGuards.empty()) {
            int p=evictionTarget;evictionTarget=-1;return {1,{p,0}};
        }
        return {1,{reserveGuards.front(),0}};
    }

    void outline(vector<int>& interior,int& remaining,double interest) {
        if(--remaining<0 || interior.size()>7)return;
        vector<int> wall;
        for(int p:interior) board.moves(p,[&](int q){
            if(!has(interior,q)) append(wall,q);
        });
        if(wall.size()>23)return;
        vector<int> grow,covered;
        int applied=0; double penalty=0;
        for(int p:wall) {
            if(!board.legal(p)) {
                grow.push_back(p);
                for(int d:{dx,dy,dx-dy}) {
                    for(auto [i,j]:{std::pair{-2,-1},std::pair{-1,1},std::pair{1,2}}) {
                        int a=p+i*d,b=p+j*d;
                        if(board[a].occupied && board[b].occupied) {
                            if(has(wall,a)) append(grow,a);
                            if(has(wall,b)) append(grow,b);
                        }
                    }
                }
                break;
            }
            auto before=board.unbannedAround(p);
            board.mark(p,1);
            penalty+=board.geometryCost(p,before);
            ++applied;
        }
        bool closed=applied==int(wall.size());
        if(closed) {
            int steps=190;
            if(coverCycles(interior,covered,steps)) {
                double v=interest-.28*wall.size()-.18*interior.size()-.95*penalty;
                if(v>roomValue) {roomValue=v;room=interior;roomWall=wall;roomCover=covered;}
            } else if(interior.size()<5) {
                for(int p:wall) if(heat(p)>.5)grow.push_back(p);
            }
        }
        for(int i=applied-1;i>=0;--i)board.mark(wall[i],-1);
        if(interior.size()==7)return;
        std::sort(grow.begin(),grow.end(),[&](int a,int b){return heat(a)>heat(b);});
        for(int p:grow) {
            if(remaining<=0)break;
            interior.push_back(p);outline(interior,remaining,interest);interior.pop_back();
        }
    }
    void findRoom() {
        lastRoomSearch=turn;
        vector<std::pair<double,std::pair<int,int>>> edges;
        for(auto h:belief)board.moves(h.p,[&](int q){
            if((distance(h.p,q)>1 && !board.prime(q)) || board.refuge(q))return;
            double repeats=std::min(heat(h.p),heat(q));
            if(repeats<1.08)return;
            edges.push_back({repeats+.2*std::max(heat(h.p),heat(q)),{h.p,q}});
        });
        if(edges.empty())return;
        ++roomAttempts;
        std::sort(edges.rbegin(),edges.rend());
        roomValue=-1.5;
        for(int i=0;i<std::min<int>(edges.size(),4);++i) {
            auto [interest,edge]=edges[i];
            vector<int> interior{edge.first,edge.second};
            int work=65;
            outline(interior,work,std::min(15.,2.2*interest));
        }
        roomContact=turn;gateSince=0;
    }
    bool useRoom(Action& a) {
        if(room.empty() && turn>=6 && bank==4 && turn-lastRoomSearch>=6 && roomAttempts<140)
            findRoom();
        if(room.empty())return false;
        bool inside=true,near=false;
        for(auto h:belief) {
            inside&=has(room,h.p);
            for(int p:room)near|=distance(h.p,p)<=3;
        }
        if(near)roomContact=turn;
        if(turn-roomContact>5 || (gateSince && turn-gateSince>16)) {room.clear();return false;}
        vector<int> missing;
        for(int p:roomWall) if(!board[p].occupied) {
            if(!board.legal(p)){room.clear();return false;}
            missing.push_back(p);
        }
        if(missing.size()<=2) {
            if(!gateSince)gateSince=turn;
            if(inside && int(missing.size())<=bank/2) {
                a.k=int(missing.size());
                for(int j=0;j<a.k;++j)a.p[j]=missing[j];
                cleanup=roomCover; confined=true;
            }
            return true;
        }
        if(bank!=4)return true;
        int pick=-1;double best=-1e50;
        for(int p:missing) {
            double at=0;
            for(auto h:belief)if(h.p==p)at+=h.weight;
            if(at>.98)continue;
            // Leave frequently traveled entrances as the last two gates.
            double v=-std::min(7.,heat(p))-.25*distance(p,belief[0].p)-3*at;
            v+=board.allowsSetup(p)?3:0;
            auto before=board.unbannedAround(p);
            board.mark(p,1);
            double harm=board.geometryCost(p,before);
            board.mark(p,-1);
            if(harm>=1)continue;
            v-=8*harm;
            if(v>best){best=v;pick=p;}
        }
        if(pick<0){room.clear();return false;}
        a={1,{pick,0}};return true;
    }
    // If all ordinary placements have stalled for a long time, break a
    // recurrent route. Compare the routes to permanent refuges after the
    // placement, including a possible second trap guarding the approach.
    Action breakLoop() {
        if(turn<3500 || turn-lastPlacement<72 || bank!=4 || turn-lastRescue<4)return {};
        lastRescue=turn;
        vector<int> hot;
        for(auto h:belief) {
            append(hot,h.p);board.moves(h.p,[&](int q){append(hot,q);});
        }
        std::sort(hot.begin(),hot.end(),[&](int p,int q){return heat(p)>heat(q);});
        double best=-1e100;Action bestAction;
        for(int p:hot) {
            if(heat(p)<2.3)break;
            if(!board.legal(p))continue;
            double at=0;
            for(auto h:belief)if(h.p==p)at=h.weight;
            vector<int> guards;
            for(auto h:belief)board.moves(h.p,[&](int q){
                if(q!=p && board.legal(q))append(guards,q);
            });
            guards.push_back(-1);
            for(int guard:guards) {
                if(guard>=0 && (at>.3 || !board.compatible(p,guard)))continue;
                int spent=guard<0?1:2;
                board.mark(p,1);if(guard>=0)board.mark(guard,1);
                vector<int> queue;
                for(auto h:belief)board.moves(h.p,[&](int q){
                    if(board.finish(q)>(5-2*spent)/2)append(queue,q);
                });
                size_t end=queue.size();
                int depth=1,first=12;
                double danger=0;
                for(size_t i=0;i<queue.size() && i<190;++i) {
                    if(i==end){++depth;end=queue.size();}
                    if(depth>8)break;
                    int u=queue[i];
                    if(board.refuge(u)) {
                        first=std::min(first,depth);
                        danger+=std::min(8.0,heat(u))/(1+depth);
                    }
                    board.moves(u,[&](int q){
                        if(queue.size()<230 && board.finish(q)>std::min(4,5-2*spent+depth)/2)
                            append(queue,q);
                    });
                }
                if(guard>=0)board.mark(guard,-1);
                board.mark(p,-1);
                double score=2.8*first-.9*danger+std::min(9.0,heat(p))-.12*queue.size()-2*at-2*spent;
                if(score>best) {best=score;bestAction={spent,{p,guard}};}
            }
        }
        if(bestAction.k) {room.clear();campaign=-1;lockedTarget=-1;prepared.clear();stake=-1;}
        return bestAction;
    }
    bool coverCycles(const vector<int>& cells,vector<int>& cover,int& budget) {
        if(--budget<0) return false;
        int a=-1,b=-1;
        for(int p:cells) if(!board[p].occupied) {
            board.moves(p,[&](int q){
                if(a<0 && (distance(p,q)==1 || board.prime(q))) {a=p;b=q;}
            });
            if(a>=0) break;
        }
        if(a<0) return true;
        for(int p:{a,b}) if(board.legal(p)) {
            cover.push_back(p);board.mark(p,1);
            bool ok=coverCycles(cells,cover,budget);
            board.mark(p,-1);
            if(ok)return true;
            cover.pop_back();
        }
        return false;
    }
    bool cutPocket(const vector<int>& roots,Action placed,int coins,Action& answer) {
        constexpr size_t limit=9;
        vector<int> region=roots;
        for(size_t i=0;i<region.size() && region.size()<=limit;++i)
            board.moves(region[i],[&](int q){if(region.size()<=limit)append(region,q);});
        if(region.size()<=limit) {
            int budget=320;vector<int> cover;
            if(coverCycles(region,cover,budget)) {
                cleanup=std::move(cover);answer=placed;confined=true;return true;
            }
        }
        if(!coins || ++pocketWork>260000) return false;
        // Every cut confining the roots to at most nine cells must meet
        // this witnessed breadth-first tree, including all of its parents.
        for(size_t i=roots.size();i<region.size();++i) if(board.legal(region[i])) {
            int p=region[i];
            board.mark(p,1);
            Action next=placed;next.p[next.k++]=p;
            bool ok=cutPocket(roots,next,coins-1,answer);
            board.mark(p,-1);
            if(ok)return true;
        }
        return false;
    }
    bool seekPocket(Action& action) {
        if(confined) {
            if(retry>=0 && bank>=2) {action={1,{retry,0}};return true;}
            if(bank>=3) for(int p:cleanup) if(!board[p].occupied) {
                action={1,{p,0}};return true;
            }
            action={};return true;
        }
        if(turn<8 || bank<2 || pocketWork>=260000 || belief.size()>4)return false;
        vector<int> pos;
        uint64_t key=board.signature;
        bool close=false;
        for(auto h:belief) {
            pos.push_back(h.p);key^=Board::mix(uint64_t(1ULL<<33)+h.p);
            close|=board[h.p].blockedOne>0 || board[h.p].blockedTwo>0;
        }
        if(!close)return false;
        auto it=checkedPocket.find(key);
        if(it!=checkedPocket.end() && it->second>=bank/2)return false;
        if(checkedPocket.size()>20000)checkedPocket.clear();
        checkedPocket[key]=bank/2;
        return cutPocket(pos,{},bank/2,action);
    }
    Action endStall() {
        if(bank<2 || turn<160) return {};
        if(campaign>=0) {
            if(board[campaign].occupied) campaign=-1;
            else if(board.finish(campaign)<=2) {
                append(watch,campaign);stake=campaign;stakeUntil=turn+10;campaign=-1;
            }
            else {
                for(auto h:belief) if(distance(h.p,campaign)<=4)campaignSeen=turn;
                if(turn-campaignSeen>9)campaign=-1;
                for(int p:campaignExits) if(!board[p].occupied && !board.legal(p)) campaign=-1;
            }
        }
        if(campaign<0 && turn%2==0) {
            vector<int> hot;
            for(auto h:belief) {
                append(hot,h.p);board.moves(h.p,[&](int q){append(hot,q);});
            }
            std::sort(hot.begin(),hot.end(),[&](int p,int q){return heat(p)>heat(q);});
            double bestJob=-1e100;
            for(int p:hot) {
                if(heat(p)<3.4)break;
                if(board.finish(p)<=2) continue;
                auto consider=[&](const vector<int>& job,double bonus) {
                    if(job.empty())return;
                    double score=std::min(12.0,heat(p))+bonus-.6*job.size();
                    bool pocketLost=false;
                    for(int q:job) {
                        if(!board.allowsSetup(q)) score-=15;
                        score+=std::min(3.0,heat(q))*.18;
                        auto before=board.unbannedAround(q);
                        board.mark(q,1);
                        pocketLost|=board.geometryCost(q,before)>=1;
                    }
                    for(int k=int(job.size())-1;k>=0;k--)board.mark(job[k],-1);
                    if(!pocketLost && score>bestJob) {
                        bestJob=score;campaign=p;campaignSeen=turn;campaignExits=job;
                    }
                };
                if(board.legal(p)) consider({p},0);
                vector<int> open;
                if(ring(p,open)) {
                    std::sort(open.begin(),open.end(),[&](int a,int b){return heat(a)>heat(b);});
                    if(open.size()>2)consider(vector<int>(open.begin()+2,open.end()),2.0);
                } else if(!board.legal(p) && board.canCloseStar(p)) {
                    open.clear();
                    board.moves(p,[&](int q){
                        if(distance(p,q)==1 || board.prime(q))open.push_back(q);
                    });
                    consider(open,-1);
                }
            }
        }
        if(campaign<0) return {};
        int pick=-1;double best=-1e80;
        for(int p:campaignExits) if(board.legal(p)) {
            double at=0;
            for(auto h:belief) if(h.p==p)at=h.weight;
            if(at>0 && bank<4)continue;
            double v=heat(p)-4*at+1.2*board.prime(p);
            board.mark(p,1);
            bool shelter=false;
            for(auto h:belief) board.moves(h.p,[&](int q){if(board.refuge(q))shelter=true;});
            board.mark(p,-1);
            v+=6*board.allowsSetup(p)-15*shelter;
            if(v>best) {best=v;pick=p;}
        }
        if(pick>=0)return {1,{pick,0}};
        if(std::none_of(campaignExits.begin(),campaignExits.end(),[&](int p){return !board[p].occupied;}))
            campaign=-1;
        return {};
    }
    static int color(int p) {
        int c=(cx(p)-cy(p))%3;
        return c<0?c+3:c;
    }
    bool triangle(int h) {
        vector<int> ins;
        bool ok=true;
        for(int q:adjacent(h)) if(!board[q].occupied) {
            if(!board.legal(q)) {ok=false;break;}
            board.mark(q,1);ins.push_back(q);
        }
        for(int j=int(ins.size())-1;j>=0;--j) board.mark(ins[j],-1);
        return ok;
    }
    bool intactHubs(int p) {
        if((p&1)==layer) {
            for(int d:two) for(int m:{1,2}) {
                int h=p+m*d;
                if(board[h].forbidden && !board[h].occupied && !triangle(h)) return false;
            }
        } else {
            for(int x=cx(p)-3;x<=cx(p)+3;++x) for(int y=cy(p)-3;y<=cy(p)+3;++y) {
                int h=cellId(x,y,layer);
                if(color(h)==hole && distance(h,p)<=5 && board[h].forbidden &&
                    !board[h].occupied && !triangle(h)) return false;
            }
        }
        return true;
    }
    void orient(int center) {
        double best=-1e20;
        for(int l=0;l<2;++l) for(int h=0;h<3;++h) for(int w=0;w<3;++w) {
            double sc=0;
            for(int x=cx(center)-4;x<=cx(center)+4;++x) for(int y=cy(center)-4;y<=cy(center)+4;++y) {
                int p=cellId(x,y,l);
                if(color(p)!=h || distance(center,p)>7) continue;
                int ordinary=0,ports=0;
                for(int q:adjacent(p)) {
                    ordinary+=!board.prime(q);
                    ports+=board.prime(q)&&color(q)==w;
                }
                sc+=(2.0*std::min(ordinary,1)-1.2*ports-.35*board.prime(p))/(1+.22*distance(p,center));
            }
            if(sc>best){best=sc;layer=l;hole=h;whiteHole=w;}
        }
    }
    // On one bipartition, all two-step directions change triangular color.
    // Two colors can be filled together with no three in a row. A remaining
    // hub then has no jumps and its ordinary leaves must return to it.
    Action lattice() {
        if(layer<0) orient(belief[0].p);
        vector<std::pair<double,int>> order;
        for(auto& n:nodes) {
            int p=n.p;
            if(!board.legal(p)) continue;
            double current=0;
            for(auto h:belief) if(h.p==p) current=h.weight;
            if(current>.95) continue;
            bool black=(p&1)==layer;
            if(black ? color(p)==hole : !n.prime || color(p)==whiteHole) continue;
            double v=(black?2.1:-0.2) + n.proposal*2 + std::min(9.0,heat(p))*2.0
                    - n.depth*.53 - current*2;
            if(black) {
                for(int d:two) {
                    int h=p+d;
                    if(color(h)==hole && board.prime(h) && !board[h].occupied)
                        v+=.13*board[h].blockedTwo+.2*std::min(5.0,heat(h));
                }
                for(int w:adjacent(p)) if(!board.prime(w) && !board[w].occupied)
                    v+=.35*board[w].blockedOne;
            }
            order.emplace_back(v,p);
        }
        std::sort(order.begin(),order.end(),std::greater<>());
        double best=-1e50;int pick=-1;
        for(auto [v,p]:order) {
            if(v<best) break;
            if(!board.allowsSetup(p)) continue;
            auto before=board.unbannedAround(p);
            board.mark(p,1);
            double cost=board.geometryCost(p,before);
            bool ok=cost<1 && intactHubs(p);
            board.mark(p,-1);
            double sc=v-cost*((p&1)==layer?15:125);
            if(ok && sc>best){pick=p;best=sc;}
        }
        if(pick>=0) return {1,{pick,0}};
        return {};
    }

    bool preservesShots(int q) {
        for(int p:watch) if(distance(p,q)<=7 && !board[p].occupied && board.finish(p)>2) return false;
        return true;
    }
    // Complete an ambush in memory first. Two exits can be left open right
    // up to the final shot, which is particularly important on prime cells.
    void selectAmbush() {
        vector<int> targets;
        for(auto h:belief) {
            append(targets,h.p);
            board.moves(h.p,[&](int q){append(targets,q);});
        }
        std::sort(targets.begin(),targets.end(),[&](int p,int q){return heat(p)>heat(q);});
        double best=-1e10;
        lockedTarget=-1;prepared.clear();lastDesign=turn;
        for(int p:targets) {
            double interest=heat(p);
            if(interest<0.65 || board[p].occupied || board.finish(p)<=2) continue;
            vector<int> exits;
            if(!ring(p,exits)) continue;
            for(int a=0;a<int(exits.size());++a) for(int b=0;b<a;++b) {
                vector<int> job;
                double loss=0;
                for(int j=0;j<int(exits.size());++j) if(j!=a && j!=b) {
                    int q=exits[j];
                    if(!board.allowsSetup(q)) {loss=10;break;}
                    auto before=board.unbannedAround(q);
                    board.mark(q,1);
                    job.push_back(q);
                    loss+=board.geometryCost(q,before);
                    if(!preservesShots(q) || loss>1) {loss=10;break;}
                }
                if(loss<1) {
                    double score=std::min(10.0,interest)*1.3-.20*job.size()-12*loss;
                    score+=0.20*std::min(5.0,heat(exits[a])+heat(exits[b]));
                    for(int q:job) score+=0.1*std::min(3.0,heat(q));
                    if(score>best && !job.empty()) {
                        best=score;lockedTarget=p;prepared=job;lastNear=turn;
                    }
                }
                for(int j=int(job.size())-1;j>=0;--j) board.mark(job[j],-1);
            }
        }
    }
    Action ambush() {
        if(lockedTarget>=0) {
            if(board.finish(lockedTarget)<=2) {
                append(watch,lockedTarget);lockedTarget=-1;prepared.clear();
            } else {
                for(auto h:belief) if(distance(h.p,lockedTarget)<=5) lastNear=turn;
                if(turn-lastNear>9) {lockedTarget=-1;prepared.clear();}
            }
        }
        if(lockedTarget<0 && turn-lastDesign>=5 && bank==4) selectAmbush();
        if(prepared.empty() || bank<2) return {};
        int pick=-1;double best=-1e20;
        for(int p:prepared) if(!board[p].occupied) {
            if(!board.legal(p)) {lockedTarget=-1;prepared.clear();break;}
            double chance=0;
            for(auto h:belief) if(h.p==p) chance=h.weight;
            if(chance>0.95) continue;
            double val=std::min(8.0,heat(p))+board.prime(p)-chance*5;
            if(val>best) {best=val;pick=p;}
        }
        if(pick>=0 && (bank==4 || (bank==3 && heat(pick)>2))) return {1,{pick,0}};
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

    struct ShotEvent {int p,channel;Action closing;};
    int certificateWork=0;
    std::unordered_map<uint64_t,bool> certificateMiss;

    // Find a single sonar for which every possible reply identifies a
    // group with one common legal closing shot. Distinct bounce replies
    // have distinct boards, since the trap on the old position disappears.
    std::unique_ptr<Plan> closingProbe(const vector<ShotEvent>& events,Action a,int cash) {
        auto root=std::make_unique<Plan>();
        root->action=a;
        root->probe=belief[0].p;
        if(events.empty())return root;
        int x=cx(events[0].p),y=cy(events[0].p);
        int xmin=x,xmax=x,ymin=y,ymax=y,diam=0;
        vector<int> probes;
        for(auto e:events) {
            append(probes,e.p);
            xmin=std::min(xmin,cx(e.p));xmax=std::max(xmax,cx(e.p));
            ymin=std::min(ymin,cy(e.p));ymax=std::max(ymax,cy(e.p));
            diam=std::max(diam,distance(events[0].p,e.p));
        }
        int pad=std::min(diam+1,7);
        for(int i=xmin-pad;i<=xmax+pad;++i)for(int j=ymin-pad;j<=ymax+pad;++j)
            for(int b:{0,1})probes.push_back(cellId(i,j,b));
        struct Reply {int code;Action shot;};
        vector<Reply> replies;
        for(int probe:probes) {
            bool ok=true;replies.clear();
            for(const auto& e:events) {
                int bounce=e.channel/2;
                int code=bounce*1000000+2*distance(probe,e.p)+(e.channel&1);
                auto it=std::find_if(replies.begin(),replies.end(),[&](const auto& r){return r.code==code;});
                if(it==replies.end()){replies.push_back({code,e.closing});continue;}
                for(int i=0;i<e.closing.k;++i) {
                    int q=e.closing.p[i];
                    if(it->shot.contains(q))continue;
                    if(it->shot.k==cash){ok=false;break;}
                    if(bounce)board.mark(a.p[bounce-1],-1);
                    bool fits=it->shot.k==0 || board.compatible(it->shot.p[0],q);
                    if(bounce)board.mark(a.p[bounce-1],1);
                    if(!fits){ok=false;break;}
                    it->shot.p[it->shot.k++]=q;
                }
                if(!ok)break;
            }
            if(ok) {
                root->probe=probe;
                for(auto r:replies) {
                    auto child=std::make_unique<Plan>();child->action=r.shot;child->probe=probe;
                    root->branches.emplace_back(r.code,std::move(child));
                }
                return root;
            }
        }
        return {};
    }
    std::unique_ptr<Plan> twoTurn(const vector<int>& states,Action placed,int limit,int cash) {
        ++certificateWork;
        int left=limit-placed.k;
        vector<int> bestRepairs;
        vector<ShotEvent> events;
        bool flaw=false,impossibleCase=false;
        for(int p:states) {
            int bounce=0;
            for(int j=0;j<placed.k;++j)if(placed.p[j]==p)bounce=j+1;
            if(bounce)board.mark(p,-1);
            board.moves(p,[&](int q){
                if(impossibleCase)return;
                Action shot;
                shot.k=board.finish(q,&shot.p);
                if(shot.k<=cash){events.push_back({q,2*bounce+int(board.prime(p)),shot});return;}
                if(!left){impossibleCase=true;return;}
                vector<int> repairs;
                if(!placed.contains(q) && board.legal(q))repairs.push_back(q);
                // Every successful extension either blocks this landing or
                // pays for enough of its exits now. A trap on p would bounce.
                if(board.degree(q)<=cash+left) {
                    array<int,9> open{};int n=0;
                    board.moves(q,[&](int r){open[n++]=r;});
                    int done=0;
                    for(;done<n;++done) {
                        if(!board.legal(open[done]))break;
                        board.mark(open[done],1);
                    }
                    bool closable=n==done;
                    while(done)board.mark(open[--done],-1);
                    if(closable)for(int i=0;i<n;++i)
                        if(open[i]!=p && !placed.contains(open[i]))append(repairs,open[i]);
                }
                if(repairs.empty())impossibleCase=true;
                if(!flaw || repairs.size()<bestRepairs.size())bestRepairs=std::move(repairs);
                flaw=true;
            });
            if(bounce)board.mark(p,1);
            if(impossibleCase)return {};
        }
        if(!flaw) {
            auto plan=closingProbe(events,placed,cash);
            if(plan || !left)return plan;
            // Extra placements may separate an otherwise ambiguous reply.
            for(int p:states) {
                append(bestRepairs,p);board.moves(p,[&](int q){
                    append(bestRepairs,q);board.moves(q,[&](int r){append(bestRepairs,r);});
                });
            }
        }
        for(int q:bestRepairs)if(!placed.contains(q) && board.legal(q)) {
            board.mark(q,1);
            Action next=placed;next.p[next.k++]=q;
            auto plan=twoTurn(states,next,limit,cash);
            board.mark(q,-1);
            if(plan)return plan;
        }
        return {};
    }
    void tryTwoTurns() {
        if(forced || belief.size()>7 || certificateWork>340000)return;
        vector<int> states;
        uint64_t key=board.signature^Board::mix(uint64_t(bank)+37);
        for(auto h:belief){states.push_back(h.p);key^=Board::mix((1ULL<<36)+h.p);}
        if(certificateMiss.count(key))return;
        for(int k=0;k<=bank/2;++k) {
            forced=twoTurn(states,{},k,std::min(4,bank-2*k+1)/2);
            if(forced)return;
        }
        if(certificateMiss.size()>32000)certificateMiss.clear();
        certificateMiss[key]=true;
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

    double heat(int p) {
        auto& c = board[p];
        return c.visits * 36.0 / (36.0 + turn - c.lastSeen);
    }

    bool safeShot(Action a) {
        bool safe = true;
        for (int j = 0; j < a.k; ++j) {
            if(!board.allowsSetup(a.p[j])) safe=false;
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
        if (retry>=0 && bank>=2 && board.legal(retry)) return {1,{retry,0}};
        Action guarded=guardedEviction();
        if(guarded.k)return guarded;
        Action release=breakLoop();
        if(release.k)return release;
        Action trapRoom;
        if(useRoom(trapRoom))return trapRoom;
        Action eviction=endStall();
        if(eviction.k)return eviction;
        if(campaign>=0) return {};
        if(stake>=0 && turn<=stakeUntil && board.finish(stake)==2) {
            for(auto h:belief) {
                bool reachable=false;
                board.moves(h.p,[&](int q){reachable|=(q==stake);});
                if(reachable)return {};
            }
        }
        if(turn<8) return {};
        if(distance(belief[0].p,cellId(1,0,0))<30 && turn<750) {
            if(bank<4) return {};
            buildGraph();
            Action a=lattice();
            if(a.k) return a;
        }
        if(lockedTarget>=0 || (distance(belief[0].p,cellId(1,0,0))<25 && turn<340)
            || heat(belief[0].p)>2) {
            Action act=ambush();
            if(act.k || lockedTarget>=0) return act;
        }
        if (bank < 4) return {};
        buildGraph();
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
            if(!board.allowsSetup(n.p)) continue;
            auto before = board.unbannedAround(n.p);
            board.mark(n.p, 1);
            double penalty = board.geometryCost(n.p, before);
            Escape e = escape(1,penalty >= 1);
            if (!e.refuge && preservesShots(n.p)) {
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
            Action action;
            if(!forced && !seekPocket(action)) {
                tryTwoTurns();
                seekTactic();
                action=forced ? forced->action : choose();
            } else if(forced) action=forced->action;
            vector<Event> events = outcomes(action);
            int probe = forced ? forced->probe : chooseProbe(events);
            if(!forced && !confined && gateSince && !room.empty()) {
                int aim=room[turn%room.size()];
                if(std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==aim;})) probe=aim;
            }
            if(!forced && !confined && stake>=0 && turn<=stakeUntil &&
                std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==stake && e.kill;}))
                probe=stake;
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
                    if(code==bounce*1000000+2*dist+flash) { next=std::move(child); break; }
                forced=std::move(next);
            }
            bank -= 2*action.k;
            for (int j = 0; j < action.k; ++j) if (j+1 != bounce) {
                board.mark(action.p[j], 1);
                if(!room.empty() && !confined && !has(roomWall,action.p[j]))room.clear();
                lastPlacement = turn;
                if (action.p[j] == siege) siege = -1;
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
    return 0;
}
