#define main solver_entry
#include "inspectable-hunter.inc"
#undef main
#include "../engine/judge_core.hpp"
#include <random>

using namespace rabbit;
using ghost_rabbit::Pt;
using ghost_rabbit::TrapSet;

static void check(bool x) { if(!x){std::cerr<<"invalid containment proof\n";std::exit(1);} }
static Pt pt(int p) { return {cx(p)-cz(p),cy(p)-cz(p)}; }
static int key(Pt q) {
    auto c=ghost_rabbit::to_c3(q);
    return cellId(c.c1,c.c2,(q.a+q.b+300003)%3-1);
}
static void install(TrapSet& t,int p) {
    std::string message;
    check(t.validate_round_public({pt(p)},message));t.add(pt(p));
}
static void verify(const vector<int>& room,const vector<int>& wall,const vector<int>& cover,TrapSet traps) {
    for(int p:wall) install(traps,p);
    std::unordered_set<int> inside(room.begin(),room.end());
    for(int p:room){
        check(!traps.contains(pt(p)));
        vector<Pt> moves;
        ghost_rabbit::get_legal_moves(pt(p),traps.pt_set,moves);
        for(Pt v:moves)check(inside.count(key(v)));
    }
    for(int p:cover)install(traps,p);
    std::unordered_map<int,int> status;
    std::function<void(int)> dfs=[&](int p){
        check(status[p]!=1);if(status[p]==2)return;
        status[p]=1;
        vector<Pt> moves;
        ghost_rabbit::get_legal_moves(pt(p),traps.pt_set,moves);
        for(Pt v:moves)dfs(key(v));
        status[p]=2;
    };
    for(int p:room)if(!traps.contains(pt(p)))dfs(p);
}
int main() {
    Hunter h;
    std::mt19937 rng(83752);
    int found=0,total=0;
    for(int batch=0;batch<55;batch++) {
        vector<int> placed;
        TrapSet traps;
        int x0=int(rng()%51)-25,y0=int(rng()%51)-25;
        for(int i=0;i<30;i++){
            int p=cellId(x0+int(rng()%11)-5,y0+int(rng()%11)-5,rng()%2);
            if(h.board.legal(p)) {h.board.mark(p,1);placed.push_back(p);install(traps,p);}
        }
        for(int i=0;i<55;i++) {
            int p=cellId(x0+int(rng()%7)-3,y0+int(rng()%7)-3,rng()%2);
            if(h.board[p].occupied)continue;
            vector<int> options;
            h.board.moves(p,[&](int q){options.push_back(q);});
            if(options.empty())continue;
            vector<int> interior{p,options[rng()%options.size()]};
            h.room.clear();h.roomValue=-1e100;
            uint64_t signature=h.board.signature;
            int work=55;
            h.outline(interior,work,100);
            check(signature==h.board.signature);
            ++total;
            if(!h.room.empty()) {verify(h.room,h.roomWall,h.roomCover,traps);++found;}
        }
        for(auto it=placed.rbegin();it!=placed.rend();it++)h.board.mark(*it,-1);
        check(h.board.signature==0);
    }
    check(found>100);
    std::cout<<"PASS "<<found<<" feasible chamber certificates checked against judge geometry on "
             <<total<<" random start pairs; every closed chamber had an acyclic cleanup\n";
}
