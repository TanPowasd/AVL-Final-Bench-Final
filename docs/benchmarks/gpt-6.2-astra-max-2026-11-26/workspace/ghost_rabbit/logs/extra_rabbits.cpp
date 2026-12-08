#include "../engine/judge_core.hpp"
#include <map>
#include <random>
#include <tuple>

using namespace ghost_rabbit;
using std::vector;

struct HardRabbit : RabbitStrategyBase {
    std::string mode;
    std::mt19937_64 rng;
    double vx, vy;
    int tokens = 0, turn = 0;
    vector<Pt> belief{{1,0}};
    std::unordered_map<uint64_t,int> visits;
    vector<std::unordered_map<uint64_t,Pt>> history;
    Pt finalPos{1,0};
    const TrapSet* blocks{};
    struct Info {
        vector<Pt> next;
        std::array<double, 7> scores;
        bool prime, banned;
        int cost;
    };
    std::unordered_map<uint64_t,Info> cells;
    HardRabbit(std::string name,uint64_t seed) : mode(std::move(name)), rng(seed) {
        double theta = std::uniform_real_distribution<double>(0,6.283185307)(rng);
        vx = std::cos(theta); vy = std::sin(theta);
    }
    Info& info(Pt p) {
        auto [it, fresh] = cells.try_emplace(pack_pt(p));
        Info& s = it->second;
        if (fresh) {
            get_legal_moves(p,blocks->pt_set,s.next);
            s.banned = blocks->violates_local_3ap(p,false,{});
            s.prime = is_eisenstein_prime(p);
            s.cost = int(s.next.size());
            if (s.cost <= 2) {
                for (size_t i=0;i<s.next.size();i++)
                    if (blocks->violates_local_3ap(s.next[i],i>0,s.next[0])) s.cost=10;
            }
            s.scores.fill(-1e50);
        }
        return s;
    }
    double evaluate(Pt p, int depth, int h) {
        Info& s=info(p);
        if(s.scores[depth]>-1e49) return s.scores[depth];
        int budget=std::min(4,tokens+h)/2;
        if(s.cost<=budget) return s.scores[depth]=-50000.0-depth*5000.0;
        double x=p.a-0.5*p.b, y=p.b*0.8660254037844;
        double radius=std::hypot(x,y), direction=x*vx+y*vy;
        int safe=0, safePrime=0, invul=0;
        for(Pt q:s.next) {
            Info& other=info(q);
            if(other.cost>2) { safe++; safePrime+=other.prime; }
            if(s.banned && other.banned && (hex_dist(p,q)==1 || other.prime)) invul++;
        }
        double freedom=std::min<int>(3,safe)*2.8+safe*.4+safePrime*.9;
        double local=freedom+std::min<int>(3,s.next.size())+4*s.prime;
        int vc=visits[pack_pt(p)];
        if(mode=="orbit") {
            double focus=10+5*vx+2*std::sin(turn/33.);
            double angle=std::atan2(y,x)-std::atan2(vy,vx)-turn/27.;
            local+=5.8*std::cos(angle)-1.35*std::abs(radius-focus)-.35*std::min(16,vc);
        } else if(mode=="movinghome") {
            double reach=std::min(32.,turn/12.);
            double hx=reach*vx+4*std::sin(turn/44.), hy=reach*vy+4*std::cos(turn/39.);
            local+=1.15*safePrime-1.85*std::hypot(x-hx,y-hy)+.3*s.banned;
        } else if(mode=="switchback") {
            local+=4*direction+5*s.banned-.6*std::min(14,vc);
        } else if(mode=="sentinel") {
            local+=9*s.banned+4200*invul+1.4*direction-.28*radius-.4*std::min(10,vc);
        } else if(mode=="sprint") local=1.1*freedom+17*direction+3*radius-0.9*std::min(25,vc);
        else if(mode=="shelter") local+=15*s.banned+100000*invul-0.15*radius;
        else if(mode=="burrow") local+=1.3*safePrime+2*s.prime-2.2*radius;
        else if(mode=="clearance") {
            int closest=18;
            for(auto it=blocks->pts.rbegin(); it!=blocks->pts.rend() && it-blocks->pts.rbegin()<18; ++it)
                closest=std::min(closest,hex_dist(p,*it));
            local+=7*closest+4*direction-0.7*std::min(18,vc);
        } else local+=3*s.banned+1.8*direction-0.7*std::min(25,vc);
        if(depth==0) return s.scores[depth]=local;
        vector<double> options;
        for(Pt q:s.next) options.push_back(evaluate(q,depth-1,h+1));
        std::sort(options.begin(),options.end(),std::greater<double>());
        if(options.empty()) return s.scores[depth]=-100000;
        double best=options[0], runnerup=options.size()>=2?options[1]:best;
        return s.scores[depth]=0.30*local+0.70*best-std::min(4.0,0.085*(best-runnerup));
    }
    bool step(const TrapSet&,const vector<Pt>& placed, Pt sonar,int maxTraps,
              TrapSet& next,StepOutcome& out,std::string&) override {
        ++turn;
        tokens=std::min(4,tokens+1)-2*int(placed.size());
        if((mode=="wander" && turn%13==0) || (mode=="switchback" && turn%61==0) || (mode=="sentinel" && turn%43==0)) {
            double theta=std::uniform_real_distribution<double>(0,6.283185307)(rng);
            vx=std::cos(theta); vy=std::sin(theta);
        }
        bool quantum=mode=="shadow" || mode=="shelter" || mode=="switchback" || mode=="sentinel";
        struct Group {
            vector<Pt> points;
            std::unordered_map<uint64_t,Pt> parent;
            double best=-1e100;
            Pt witness{};
        };
        std::map<std::tuple<int,int,int>, Group> groups;
        for (int bounce=0;bounce<=int(placed.size());bounce++) {
            TrapSet temp=next;
            for(int j=0;j<int(placed.size());j++) if(j+1!=bounce) temp.add(placed[j]);
            if(temp.size()>maxTraps) continue;
            blocks=&temp;
            cells.clear();
            for(Pt u:belief) {
                int actual=0;
                for(int j=0;j<int(placed.size());j++) if(placed[j]==u) actual=j+1;
                if(actual!=bounce) continue;
                int flash=is_eisenstein_prime(u);
                vector<Pt> choices;
                get_legal_moves(u,temp.pt_set,choices);
                for(Pt q:choices) {
                    auto& g=groups[{bounce,flash,hex_dist(q,sonar)}];
                    if(!g.parent.emplace(pack_pt(q),u).second) continue;
                    g.points.push_back(q);
                    double val=evaluate(q,4,1);
                    double noise=mode=="wander"?7.5:0.7;
                    val+=std::uniform_real_distribution<double>(-noise,noise)(rng);
                    if(val>g.best) { g.best=val; g.witness=q; }
                }
            }
        }
        out=StepOutcome{};
        auto record=[&](int bounce) {
            for(int j=0;j<int(placed.size());j++) if(j+1!=bounce) {
                next.add(placed[j]); out.landed.push_back(placed[j]);
            }
        };
        if(groups.empty()) {
            finalPos=belief.front();
            int bounce=0;
            for(int j=0;j<int(placed.size());j++) if(placed[j]==finalPos) bounce=j+1;
            record(bounce);
            out.status=1; out.r_before=out.r_after=finalPos; out.bounce_idx=bounce;
            return true;
        }
        auto win=groups.begin();
        double best=-1e100;
        for(auto it=groups.begin();it!=groups.end();it++) {
            double val=it->second.best+(quantum?(mode=="sentinel"?6.8:5.6)*std::log(double(it->second.points.size())):0);
            if(val>best) {best=val;win=it;}
        }
        auto [bounce,flash,dist]=win->first;
        auto& g=win->second;
        record(bounce);
        out.status=0; out.dist=dist; out.flash=flash; out.bounce_idx=bounce;
        finalPos=g.witness;
        out.r_before=g.parent[pack_pt(finalPos)]; out.r_after=finalPos;
        visits[pack_pt(finalPos)]++;
        if(quantum) belief=std::move(g.points);
        else belief={finalPos};
        history.push_back(std::move(g.parent));
        out.belief_size=int(belief.size()); out.belief_sample=belief;
        return true;
    }
    vector<Pt> get_witness_path() const override {
        Pt p=finalPos;
        vector<Pt> path{p};
        for(auto it=history.rbegin();it!=history.rend();it++) {
            p=it->at(pack_pt(p)); path.push_back(p);
        }
        std::reverse(path.begin(),path.end());
        return path;
    }
};
int main(int argc,char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    RunConfig cfg;
    if(!parse_cli_args(argc,argv,cfg)) return 2;
    HardRabbit rabbit(cfg.strategy_name,cfg.seed);
    MatchSummary result=run_interactive_session(rabbit,cfg);
    if(!cfg.result_path.empty()) write_result_json(cfg.result_path,result);
    if(!cfg.replay_path.empty()) write_replay_json(cfg.replay_path,result);
}
