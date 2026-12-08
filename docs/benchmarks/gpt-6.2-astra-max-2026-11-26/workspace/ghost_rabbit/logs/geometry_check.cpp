#define main interactive_solver_entry
#include "../../submissions/ghost_rabbit.cpp"
#undef main
#include "../engine/judge_core.hpp"
#include <cstdlib>
#include <random>

using rabbit::Board;
using ghost_rabbit::Pt;
using ghost_rabbit::TrapSet;
using std::vector;

static void check(bool x) { if(!x) {std::cerr<<"geometry mismatch\n";std::exit(1);} }
static Pt pt(int p) { return {rabbit::cx(p)-rabbit::cz(p),rabbit::cy(p)-rabbit::cz(p)}; }
static int id(Pt p) {
    auto c=ghost_rabbit::to_c3(p);
    return rabbit::cellId(c.c1,c.c2,(p.a+p.b+300003)%3-1);
}
int main() {
    Board board;
    std::mt19937 rng(8377451);
    vector<int> local;
    for(int x=-9;x<=9;x++)for(int y=-9;y<=9;y++)for(int b:{0,1})
        local.push_back(rabbit::cellId(x,y,b));
    for(int i=0;i<12000;i++){
        int p=rabbit::cellId(int(rng()%10003)-5001,int(rng()%10003)-5001,rng()%2);
        int q=rabbit::cellId(int(rng()%10003)-5001,int(rng()%10003)-5001,rng()%2);
        check(id(pt(p))==p && id(pt(q))==q);
        check(rabbit::distance(p,q)==ghost_rabbit::hex_dist(pt(p),pt(q)));
        check(board.prime(p)==ghost_rabbit::is_eisenstein_prime(pt(p)));
    }
    for(int a=-750;a<=750;a++)if(a%3)for(Pt p:vector<Pt>{{a,0},{0,a},{a,a}}) {
        check(pt(id(p))==p);
        check(board.prime(id(p))==ghost_rabbit::is_eisenstein_prime(p));
    }
    int tests=0,adds=0,undos=0;
    for(int batch=0;batch<75;batch++) {
        TrapSet traps;vector<int> installed;
        for(int j=0;j<160;j++){
            int p=local[rng()%local.size()];
            if(board.legal(p)){
                board.mark(p,1);traps.add(pt(p));installed.push_back(p);adds++;
            }
            for(int k=0;k<12;k++) {
                int u=local[rng()%local.size()],v=local[rng()%local.size()];
                check(board.legal(u)==(!traps.contains(pt(u))&&!traps.violates_local_3ap(pt(u),false,{})));
                vector<Pt> next;
                ghost_rabbit::get_legal_moves(pt(u),traps.pt_set,next);
                check(board.degree(u)==int(next.size()));
                vector<int> ours,reference;
                board.moves(u,[&](int cell){ours.push_back(cell);});
                for(Pt q:next)reference.push_back(id(q));
                std::sort(ours.begin(),ours.end()); std::sort(reference.begin(),reference.end());
                check(ours==reference);
                int cost=rabbit::impossible;
                std::string why;
                if(next.size()<=2 && traps.validate_round_public(next,why))cost=int(next.size());
                check(cost==board.finish(u));
                check(board.compatible(u,v)==traps.validate_round_public({pt(u),pt(v)},why));
                if(board.legal(v)) {
                    auto signature=board.signature;
                    board.mark(v,1);board.mark(v,-1);
                    check(board.signature==signature);undos++;
                }
                tests++;
            }
        }
        for(auto it=installed.rbegin();it!=installed.rend();++it)board.mark(*it,-1);
        check(board.signature==0);
        for(int p:local)check(board.legal(p)&&board[p].blockedOne==0&&board[p].blockedTwo==0);
    }
    std::cout<<"PASS 12000 distance and primality pairs; "<<tests<<" dense-board queries; "
             <<adds<<" committed and reversed placements; "<<undos<<" speculative undo checks\n";
}
