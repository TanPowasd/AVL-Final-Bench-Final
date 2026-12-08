#define main submitted_main
#include "followup-final-inspect.inc"
#undef main
#include "../engine/judge_core.hpp"
#include <random>

using namespace rabbit;
using ghost_rabbit::Pt;
using ghost_rabbit::TrapSet;
static Pt pt(int p){return {cx(p)-cz(p),cy(p)-cz(p)};}
static void check(bool a){if(!a){std::cerr<<"judge mismatch\n";std::exit(1);}}
static bool vulnerable(TrapSet& state,Pt h) {
    if(state.contains(h) || !state.violates_local_3ap(h,false,{}))return false;
    vector<Pt> destinations;
    ghost_rabbit::get_legal_moves(h,state.pt_set,destinations);
    size_t original=state.pts.size();
    bool result=false;
    for(Pt q:destinations) {
        if(ghost_rabbit::hex_dist(h,q)!=1 && !ghost_rabbit::is_eisenstein_prime(q))continue;
        if(state.violates_local_3ap(q,false,{})){result=true;break;}
        state.add(q);
    }
    while(state.pts.size()>original){
        state.pt_set.erase(ghost_rabbit::pack_pt(state.pts.back()));
        state.pts.pop_back();
    }
    return result;
}
int main() {
    std::mt19937 rng(301412);
    Hunter h;
    int changes=0,recovered=0,finals=0,options=0,improved=0;
    for(int b=0;b<700;++b) {
        int x=int(rng()%61)-30,y=int(rng()%61)-30;
        vector<int> installed;TrapSet base;
        for(int k=0;k<25+b%100;++k) {
            int p=cellId(x+int(rng()%9)-4,y+int(rng()%9)-4,rng()%2);
            if(!h.board.legal(p))continue;
            h.board.mark(p,1);base.add(pt(p));installed.push_back(p);
        }
        for(int k=0;k<26;++k) {
            int p=cellId(x+int(rng()%9)-4,y+int(rng()%9)-4,rng()%2);
            if(!h.board.legal(p))continue;
            bool admissible=true,wasRejected=false;
            TrapSet next=base;next.add(pt(p));
            for(int a=cx(p)-4;a<=cx(p)+4;++a)for(int c=cy(p)-4;c<=cy(p)+4;++c)
                for(int bit:{0,1}) {
                    int v=cellId(a,c,bit);
                    if(vulnerable(next,pt(v))) {
                        if(distance(v,p)<=6)wasRejected=true;
                        if(!vulnerable(base,pt(v)))admissible=false;
                    }
                }
            uint64_t sig=h.board.signature;
            check(h.board.allowsSetup(p)==admissible);
            check(h.board.allowsSetup(p)==admissible && h.board.signature==sig);
            ++changes;recovered+=wasRejected && admissible;
        }
        for(int k=0;k<24;++k) {
            h.belief.clear();h.bank=1+rng()%4;
            vector<vector<Pt>> exits;
            vector<Pt> targets;
            for(int j=0;j<9;++j) {
                int p=cellId(x+int(rng()%7)-3,y+int(rng()%7)-3,rng()%2);
                if(h.board[p].occupied)continue;
                bool found=false;for(auto v:h.belief)found|=v.p==p;
                if(found)continue;
                h.belief.push_back({p,double(1+rng()%40)});
                vector<Pt> e;ghost_rabbit::get_legal_moves(pt(p),base.pt_set,e);
                for(Pt q:e)if(std::find(targets.begin(),targets.end(),q)==targets.end())targets.push_back(q);
                exits.push_back(std::move(e));
            }
            if(h.belief.empty())continue;
            auto mass=[&](const vector<Pt>& a){
                double sum=0;
                for(int j=0;j<int(exits.size());++j){
                    bool all=true;for(Pt q:exits[j])all&=std::find(a.begin(),a.end(),q)!=a.end();
                    if(all)sum+=h.belief[j].weight;
                }
                return sum;
            };
            std::string why;
            double best=mass({}),old=0,rank=0;
            for(int i=0;i<int(exits.size());++i) {
                const auto& e=exits[i];int n=int(e.size());
                if(n>h.bank/2 || (n==0 && exits.size()>1) || !base.validate_round_public(e,why))continue;
                double w=h.belief[i].weight/(1.+.08*n);
                if(w>rank){old=mass(e);rank=w;}
            }
            old=std::max(old,mass({}));
            for(int i=0;i<int(targets.size()) && h.bank>=2;++i) {
                vector<Pt> one{targets[i]};
                if(base.validate_round_public(one,why)){best=std::max(best,mass(one));++options;}
                if(h.bank==4)for(int j=0;j<i;++j) {
                    vector<Pt> pair{targets[i],targets[j]};
                    if(base.validate_round_public(pair,why)){best=std::max(best,mass(pair));++options;}
                }
            }
            Action selected=h.lastShot();vector<Pt> move;
            for(int j=0;j<selected.k;++j)move.push_back(pt(selected.p[j]));
            check(2*selected.k<=h.bank && base.validate_round_public(move,why) && mass(move)==best);
            ++finals;improved+=best>old;
        }
        for(auto it=installed.rbegin();it!=installed.rend();++it)h.board.mark(*it,-1);
        check(h.board.signature==0);
    }
    check(changes>6000 && recovered>100 && finals>13000 && improved>20);
    std::cout<<"PASS "<<changes<<" sanctuary changes matched the judge, "<<recovered
        <<" safe placements recovered from the old blanket veto; "<<finals
        <<" final-turn information sets and "<<options<<" legal trap choices checked exhaustively, "
        <<improved<<" strictly larger capture masses than the previous per-position shot ranking\n";
}
