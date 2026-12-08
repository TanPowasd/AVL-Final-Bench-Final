#define main original_main
#include "followup-inspect.inc"
#undef main
#include "../engine/judge_core.hpp"
#include <random>

using namespace rabbit;
using ghost_rabbit::Pt;
using ghost_rabbit::TrapSet;
static Pt pt(int p){return {cx(p)-cz(p),cy(p)-cz(p)};}
static void require(bool ok){if(!ok){std::cerr<<"invalid proof\n";std::exit(1);}}
static void add(vector<int>& v,int p){if(std::find(v.begin(),v.end(),p)==v.end())v.push_back(p);}
static int audit(const Hunter::Plan& plan,const vector<int>& roots,const TrapSet& original,int bank) {
    int bounced=0;
    for(int p:roots) {
        TrapSet initial=original; vector<Pt> placed;
        for(int j=0;j<plan.action.k;++j)placed.push_back(pt(plan.action.p[j]));
        std::string why;require(initial.validate_round_public(placed,why));
        int bounce=0;
        for(int j=0;j<int(placed.size());++j)if(placed[j]==pt(p))bounce=j+1;else initial.add(placed[j]);
        vector<Pt> choices;ghost_rabbit::get_legal_moves(pt(p),initial.pt_set,choices);
        for(Pt q:choices) {
            int reply=bounce*1000000+2*ghost_rabbit::hex_dist(q,pt(plan.probe))+ghost_rabbit::is_eisenstein_prime(pt(p));
            auto branch=std::find_if(plan.branches.begin(),plan.branches.end(),[&](auto& v){return v.first==reply;});
            require(branch!=plan.branches.end());
            Action a=branch->second->action;
            require(2*a.k<=std::min(4,bank-2*plan.action.k+1));
            TrapSet end=initial;vector<Pt> traps;
            for(int j=0;j<a.k;++j)traps.push_back(pt(a.p[j]));
            require(end.validate_round_public(traps,why));
            for(Pt trap:traps)if(trap!=q)end.add(trap);
            vector<Pt> next;ghost_rabbit::get_legal_moves(q,end.pt_set,next);require(next.empty());
            bounced+=bounce!=0;
        }
    }
    return bounced;
}
int main() {
    Hunter h;int tried=0,valid=0,extra=0,bounces=0;
    std::mt19937 rng(605148);
    for(int t=0;t<80000 && extra<150;++t) {
        int p0=cellId(int(rng()%141)-70,int(rng()%141)-70,rng()%2);
        if(!h.board.prime(p0))continue;
        int p1=p0+two[rng()%6];
        if(h.board.prime(p1))continue;
        int q=adjacent(p1)[rng()%3];
        if(h.board.prime(q) || distance(q,p0)==1)continue;
        vector<int> set;
        h.board.moves(p0,[&](int u){if(u!=p1 && rng()%6)add(set,u);});
        h.board.moves(p1,[&](int u){if(u!=q)add(set,u);});
        h.board.moves(q,[&](int u){if(u!=p1)add(set,u);});
        int d=two[rng()%6];
        add(set,q+d);add(set,q-d);
        TrapSet reference;int n=0;
        for(int r:set) {
            if(r==p0 || r==p1 || r==q || !h.board.legal(r))break;
            h.board.mark(r,1);reference.add(pt(r));++n;
        }
        if(n==int(set.size()) && h.board.legal(p1) && h.board[q].forbidden) {
            ++tried;
            vector<int> roots{p0,p1};
            for(int k=0;k<=2;++k) {
                auto plan=h.twoTurn(roots,{},k,std::min(4,5-2*k)/2);
                if(!plan)continue;
                ++valid;bounces+=audit(*plan,roots,reference,4);
                h.effort=4000;h.failed.clear();if(!h.prove(roots,4,2))++extra;
                break;
            }
        }
        while(n)h.board.mark(set[--n],-1);
    }
    std::cout<<tried<<" geometric fixtures, "<<valid<<" complete certificates, "<<extra
        <<" beyond prior two-turn search, "<<bounces<<" verified branches with bounce\n";
    return (extra>0 && bounces>0)?0:1;
}
