#define main solver_program
#include "followup-inspect.inc"
#undef main
#include "../engine/judge_core.hpp"
#include <random>

using namespace rabbit;
using ghost_rabbit::Pt;
using ghost_rabbit::TrapSet;
static Pt point(int p){return {cx(p)-cz(p),cy(p)-cz(p)};}
static void verifyLine(bool valid,int line){if(!valid){std::cerr<<"oracle mismatch on line "<<line<<'\n';std::exit(1);}}
#define check(expr) verifyLine((expr),__LINE__)
static bool insertRound(TrapSet& b,Action a,Pt current,int& bounce) {
    vector<Pt> all;
    for(int j=0;j<a.k;++j)all.push_back(point(a.p[j]));
    std::string why;
    if(!b.validate_round_public(all,why))return false;
    bounce=0;
    for(int j=0;j<a.k;++j)if(all[j]==current)bounce=j+1;else b.add(all[j]);
    return true;
}
static bool hazard(TrapSet& b,Pt h) {
    if(b.contains(h) || !b.violates_local_3ap(h,false,{}))return false;
    vector<Pt> moves;
    ghost_rabbit::get_legal_moves(h,b.pt_set,moves);
    size_t n=b.pts.size();
    bool bad=false;
    for(Pt p:moves)if(ghost_rabbit::hex_dist(h,p)==1 || ghost_rabbit::is_eisenstein_prime(p)) {
        if(b.violates_local_3ap(p,false,{})){bad=true;break;}
        b.add(p);
    }
    while(b.pts.size()>n){b.pt_set.erase(ghost_rabbit::pack_pt(b.pts.back()));b.pts.pop_back();}
    return bad;
}
int main() {
    Hunter h;
    std::mt19937 rng(629505);
    int geometry=0,positions=0,plans=0,branches=0,bounces=0,multi=0,additional=0;
    for(int batch=0;batch<1000;++batch) {
        int x=int(rng()%81)-40,y=int(rng()%81)-40;
        vector<int> placed;TrapSet base;
        for(int i=0;i<30+batch%60;++i) {
            int p=cellId(x+int(rng()%9)-4,y+int(rng()%9)-4,rng()%2);
            if(!h.board.legal(p))continue;
            h.board.mark(p,1);placed.push_back(p);base.add(point(p));
        }
        for(int j=0;j<22;++j) {
            int p=cellId(x+int(rng()%7)-3,y+int(rng()%7)-3,rng()%2);
            if(!h.board.legal(p))continue;
            TrapSet after=base;after.add(point(p));bool allowed=true;
            for(int a=cx(p)-4;a<=cx(p)+4 && allowed;++a)for(int z=cy(p)-4;z<=cy(p)+4 && allowed;++z)
                for(int bit:{0,1}) {
                    int v=cellId(a,z,bit);
                    if(hazard(after,point(v)) && !hazard(base,point(v)))allowed=false;
                }
            check(allowed==h.board.allowsSetup(p));++geometry;
        }
        for(int j=0;j<80;++j) {
            int p=cellId(x+int(rng()%7)-3,y+int(rng()%7)-3,rng()%2);
            if(h.board[p].occupied)continue;
            vector<int> states{p};
            if(j%3) {
                int v=p+two[rng()%6];if(!h.board[v].occupied)states.push_back(v);
            }
            int money=1+rng()%4;
            uint64_t sig=h.board.signature;
            for(int k=0;k<=money/2;++k) {
                int cash=std::min(4,money-2*k+1)/2;
                auto policy=h.twoTurn(states,{},k,cash);
                check(sig==h.board.signature);
                if(!policy)continue;
                ++plans;multi+=states.size()>1;
                h.effort=3000;h.failed.clear();
                if(!h.prove(states,money,2))++additional;
                Action action=policy->action;
                check(2*action.k<=money);
                for(int start:states) {
                    TrapSet board=base;
                    int bounce=0;
                    check(insertRound(board,action,point(start),bounce));
                    vector<Pt> outcomes;ghost_rabbit::get_legal_moves(point(start),board.pt_set,outcomes);
                    for(Pt q:outcomes) {
                        int code=bounce*1000000+2*ghost_rabbit::hex_dist(q,point(policy->probe))+
                            ghost_rabbit::is_eisenstein_prime(point(start));
                        auto it=std::find_if(policy->branches.begin(),policy->branches.end(),[&](const auto& pair){return pair.first==code;});
                        check(it!=policy->branches.end());
                        Action shot=it->second->action;
                        check(2*shot.k<=std::min(4,money-2*action.k+1));
                        TrapSet end=board;int bouncedAgain=0;
                        check(insertRound(end,shot,q,bouncedAgain));
                        vector<Pt> escaped;ghost_rabbit::get_legal_moves(q,end.pt_set,escaped);
                        check(escaped.empty());++branches;bounces+=bounce>0;
                    }
                }
                break;
            }
            ++positions;
        }
        for(auto it=placed.rbegin();it!=placed.rend();++it)h.board.mark(*it,-1);
        check(h.board.signature==0);
    }
    std::cout<<"PASS "<<geometry<<" changes to sanctuary legality; "<<positions<<" belief/bank fixtures, "
        <<plans<<" two-turn certificates ("<<multi<<" multiple-origin), "<<branches
        <<" judge-verified surviving reply branches, "<<bounces<<" with first-round bounce, "
        <<additional<<" certificates beyond the preceding two-turn search\n";
    check(plans>600 && branches>900 && multi>60 && bounces>0 && additional>0);
}
