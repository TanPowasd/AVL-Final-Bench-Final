from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
src = (root / "logs/incumbent-followup.cpp").read_text(encoding="utf-8")
variant = sys.argv[1]
if "terminal" in variant:
    code=(root/"logs/terminal.inc").read_text(encoding="utf-8")
    src=src.replace("    Action choose() {",code+"\n    Action choose() {")
    src=src.replace("            if(!forced && !seekPocket(action))","            if(turn==5000){forced.reset();action=lastShot();}\n            else if(!forced && !seekPocket(action))")
if "hybrid" in variant:
    limit=sys.argv[2]
    src=src.replace("    Action endStall() {\n        if(bank<2 || turn<160) return {};", """    double centerDistance=0,novelty=0;
    bool localHunt=false;
    Action endStall() {
        if(bank<2 || turn<(localHunt?215:160))return {};""")
    src=src.replace("        if(campaign<0) return {};\n        int pick=","        if(campaign<0 || (localHunt && bank<3)) return {};\n        int pick=")
    src=src.replace("            for (auto& h : belief) {\n                h.weight =","            double radial=0,unfamiliar=0;\n            for (auto& h : belief) {\n                h.weight =")
    src=src.replace("                board[h.p].visits =", "                radial+=h.weight*distance(h.p,cellId(1,0,0));\n                unfamiliar+=h.weight*(turn-board[h.p].lastSeen>20);\n                board[h.p].visits =")
    src=src.replace("            velX =","            centerDistance=.976*centerDistance+.024*radial;\n            novelty=.976*novelty+.024*unfamiliar;\n            if(turn==150)localHunt=centerDistance+2*novelty<"+limit+";\n            velX =")
if "shot" in variant:
    code=(root/"logs/common_shot.inc").read_text(encoding="utf-8")
    old=src.index("    Action choose() {")
    b=src.index("        if (retry>=0",old)
    src=src[:old]+code+"""\n    Action choose() {
        Action shot;
        if(bestClosure(shot,false))return shot;
"""+src[b:]
    src=src.replace("            if(!forced && !seekPocket(action))", "            if(turn==5000){forced.reset();bestClosure(action,true);}\n            else if(!forced && !seekPocket(action))")
if "group" in variant:
    src=src.replace("        bool kill;\n    };","        bool kill;\n        Action shot{};\n    };")
    src=src.replace("                bool kill = board.finish(out[j]) <=", "                Action follow;follow.k=board.finish(out[j],&follow.p);\n                bool kill = follow.k <=")
    src=src.replace("+ 0.25/k), kill});", "+ 0.25/k), kill,follow});")
    src=src.replace("                events.push_back({q,int(board.prime(p)),1.0,board.finish(q)<=cash/2});","                Action follow;follow.k=board.finish(q,&follow.p);\n                events.push_back({q,int(board.prime(p)),1.0,follow.k<=cash/2,follow});")
    src=src.replace("double sum = 0, kill = 0, bestKill = 0;","double sum = 0, kill = 0, bestKill = 0; bool common=true; Action shot{};")
    src=src.replace("                b.sum += e.weight;", """                b.sum += e.weight;
                if(!e.kill)b.common=false;
                if(b.common) {
                    Action larger=e.shot,smaller=b.shot;
                    if(larger.k<smaller.k)std::swap(larger,smaller);
                    for(int j=0;j<smaller.k;++j)if(!larger.contains(smaller.p[j]))b.common=false;
                    b.shot=larger;
                }""")
    src=src.replace("                biggest = std::max(biggest,b.count);","                if(b.common){b={};continue;}\n                biggest = std::max(biggest,b.count);")
if "room" in variant:
    code=(root/"logs/room_memory.inc").read_text(encoding="utf-8")
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        if(missing.size()<=2) {","        if(missing.size()<=2) {\n            rememberRoom(missing);")
    src=src.replace("        if(turn<8 || bank<2 || pocketWork", "        if(revisitRoom(action))return true;\n        if(turn<8 || bank<2 || pocketWork")
    src=src.replace("int chooseProbe(const vector<Event>& events)","int chooseProbe(const vector<Event>& events,const vector<int>* interior=nullptr)")
    src=src.replace("double sum = 0, kill = 0, bestKill = 0;","double sum = 0, kill = 0, bestKill = 0, inside=0; int inCount=0;")
    src=src.replace("                b.sum += e.weight;","                b.sum += e.weight;\n                if(interior && has(*interior,e.p)){b.inside+=e.weight;++b.inCount;}")
    src=src.replace("                b = {};","                if(b.inCount && b.inCount<b.count)v+=24*b.inside+1.5*b.inCount;\n                b = {};")
    i=src.index("            int probe = forced ?")
    j=src.index("            if(!forced && !confined && stake",i)
    src=src[:i]+"""            const vector<int>* gates=(!confined && gateSince && !room.empty())?&room:nullptr;
            int probe = forced ? forced->probe : chooseProbe(events,gates);
"""+src[j:]
if "wide" in variant:
    src=src.replace("if(v>roomValue) {roomValue=v;room=interior;roomWall=wall;roomCover=covered;}", """for(int p:interior)v+=.50*std::min(5.,heat(p));
                if(v>roomValue) {roomValue=v;room=interior;roomWall=wall;roomCover=covered;}
                if(interior.size()<5) {
                    vector<int> entrants;
                    for(int p:wall)if(heat(p)>.65)entrants.push_back(p);
                    std::sort(entrants.begin(),entrants.end(),[&](int a,int b){return heat(a)>heat(b);});
                    for(int i=0;i<std::min<int>(2,entrants.size());++i)grow.push_back(entrants[i]);
                }""")
    src=src.replace("int work=65;\n            outline","int work=100;\n            outline")
if "route" in variant:
    code=(root/"logs/prime_campaign.inc").read_text(encoding="utf-8")
    for sym,val in zip(["ROUTE_START","ROUTE_CONFIDENCE","ROUTE_RISK"],sys.argv[2:5],strict=True):
        code=code.replace(sym,val)
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action routes=clearPrimeRoutes();\n        if(routes.k)return routes;\n        Action release=breakLoop();")
    src=src.replace("            retry=bounce", "            primeFidelity=.96*primeFidelity+.04*flash;\n            retry=bounce")
if "rescue" in variant:
    code=(root/"logs/rescue.inc").read_text(encoding="utf-8").replace("RESCUE_START",sys.argv[-1])
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action guarded=guardedEviction();\n        if(guarded.k)return guarded;\n        Action release=breakLoop();")
if "cash" in variant:
    opening,ready=sys.argv[2:4]
    src=src.replace("if(bank<2 || turn<160) return {};", "if(bank<2 || turn<"+opening+") return {};")
    src=src.replace("        if(campaign<0) return {};\n        int pick=","        if(campaign<0 || bank<"+ready+") return {};\n        int pick=")
if "ready" in variant:
    floor,target,cap=map(int,sys.argv[2:5])
    src=src.replace("    Action endStall() {\n        if(bank<2 || turn<160) return {};",f"""    bool evictionReady=false;
    Action endStall() {{
        if(bank<2 || turn<{floor})return {{}};
        if(!evictionReady) {{
            int center=belief[0].p,density=0;
            for(int x=cx(center)-3;x<=cx(center)+3;++x)
                for(int y=cy(center)-3;y<=cy(center)+3;++y)for(int b:{{0,1}}) {{
                    int p=cellId(x,y,b);
                    density+=board[p].occupied && distance(center,p)<=6;
                }}
            evictionReady=density>={target} || turn>={cap} || turn-lastPlacement>=18;
            if(!evictionReady)return {{}};
        }}""")
    src=src.replace("        if(campaign<0) return {};\n        int pick=","        if(campaign<0 || bank<3) return {};\n        int pick=")
if "pivot" in variant:
    old="                if(board.legal(p)) consider({p},0);"
    src=src.replace(old,old+"""
                if(board.prime(p)) {
                    vector<int> jumps;
                    board.moves(p,[&](int q){if(board.prime(q))jumps.push_back(q);});
                    std::sort(jumps.begin(),jumps.end(),[&](int a,int b){return heat(a)>heat(b);});
                    auto route=[&](int gate) {
                        vector<int> job; bool legal=true;
                        for(int q:jumps)if(q!=gate) {
                            if(!board.legal(q)){legal=false;break;}
                            board.mark(q,1);job.push_back(q);
                        }
                        for(auto it=job.rbegin();it!=job.rend();++it)board.mark(*it,-1);
                        if(legal)consider(job,gate<0?3.2:.9+.20*std::min(8.,heat(gate)));
                    };
                    route(-1);
                    for(int i=0;i<std::min<int>(3,jumps.size());++i)route(jumps[i]);
                }""")
if "cert" in variant:
    code=(root/"logs/two_turn.inc").read_text(encoding="utf-8")
    src=src.replace("    void seekTactic()",code+"\n    void seekTactic()")
    src=src.replace("                seekTactic();","                tryTwoTurns();\n                seekTactic();")
    src=src.replace("if(!bounce && code==2*dist+flash)","if(code==bounce*1000000+2*dist+flash)")
if "debt" in variant:
    gain,penalty,conflict,override=sys.argv[2:6]
    code=(root/"logs/reserve.inc").read_text(encoding="utf-8").replace("DEBT_CONFLICT",conflict)
    src=src.replace("    bool refuge(int p)",code+"\n    bool refuge(int p)")
    src=src.replace("            if(black ? color(p)==hole : !n.prime || color(p)==whiteHole) continue;",
       "            bool owed=board.required(p);\n            if((black ? color(p)==hole : !n.prime || color(p)==whiteHole) && !("+override+" && owed)) continue;")
    src=src.replace("            order.emplace_back(v,p);","            v+="+gain+"*owed;\n            order.emplace_back(v,p);")
    src=src.replace("            bool ok=cost<1 && intactHubs(p);","            bool ok=cost<1 && intactHubs(p);\n            double debt=ok?board.commitment(p,before):0.;")
    src=src.replace("            if(ok && sc>best)","            sc-="+penalty+"*debt;\n            if(ok && sc>best)")
if "star" in variant:
    code=(root/"logs/prime_star.inc").read_text(encoding="utf-8")
    for sym,val in zip(["STAR_START","STAR_COUNT","STAR_WAIT","STAR_RISK"],sys.argv[2:],strict=True):
        code=code.replace(sym,val)
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action trap;\n        if(useStar(trap))return trap;\n        Action release=breakLoop();")
    src=src.replace("            std::cout << action.k;","""            if(!forced && !confined && star.hub>=0 && star.armed &&
               std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==star.hub;}))probe=star.hub;
            std::cout << action.k;""")
if "model" in variant:
    code=(root/"logs/pursuit.inc").read_text(encoding="utf-8")
    for sym,val in zip(["MODEL_START","MODEL_IDLE","MODEL_BUDGET"],sys.argv[2:],strict=True):
        code=code.replace(sym,val)
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action forecastAction=modelPursuit();\n        if(forecastAction.k)return forecastAction;\n        Action release=breakLoop();")
    src=src.replace("            belief.clear();","            int modelFrom=belief.size()==1?belief[0].p:-1;\n            belief.clear();")
    src=src.replace("            for (auto& h : belief) {\n                h.weight =","            if(belief.size()==1)learnMove(modelFrom,belief[0].p,std::min(4,bank+1));\n            for (auto& h : belief) {\n                h.weight =")
if "decoy" in variant:
    code=(root/"logs/decoy.inc").read_text(encoding="utf-8")
    for sym,val in zip(["DECOY_START","DECOY_LIMIT","DECOY_WAIT"],sys.argv[2:],strict=True):
        code=code.replace(sym,val)
    if "branch" in variant:
        code=code.replace("distance(p,h.p)<=5","distance(p,h.p)<=7")
        code=code.replace("cx(h.p)-3","cx(h.p)-4").replace("cx(h.p)+3","cx(h.p)+4").replace("cy(h.p)-3","cy(h.p)-4").replace("cy(h.p)+3","cy(h.p)+4")
        code=code.replace("            if(std::any_of(base.begin(),base.end(),[&](int q){return !board.legal(q);}))continue;","")
        code=code.replace("                        penalty+=(board.prime(v)?1.7:.25)", "                        penalty+=(board.prime(v)?25.0:1.5)")
        i=code.index("            if(board[p].forbidden)consider(base);")
        j=code.index("\n        }",i)
        code=code[:i]+"""            vector<vector<int>> shapes(1);
            for(int r:base) {
                vector<vector<int>> next;
                for(const auto& s:shapes) {
                    if(board.legal(r)){auto direct=s;append(direct,r);next.push_back(std::move(direct));}
                    vector<int> extension=s;bool valid=true;
                    board.moves(r,[&](int u){
                        if(u==leaf || has(gates,u))return;
                        if(u==p || !board.legal(u))valid=false;
                        else append(extension,u);
                    });
                    if(valid && extension.size()<=7)next.push_back(std::move(extension));
                }
                shapes=std::move(next);
            }
            for(const auto& shape:shapes) {
                if(board[p].forbidden)consider(shape);
                else for(int d:two)for(int t:{-1,2}) {
                    vector<int> prep=shape;
                    int a=p+d,b=p+t*d;
                    if(a==leaf || b==leaf || has(gates,a) || has(gates,b))continue;
                    if(!board[a].occupied)append(prep,a);
                    if(!board[b].occupied)append(prep,b);
                    consider(std::move(prep));
                }
            }"""+code[j:]
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action baited;\n        if(useDecoy(baited))return baited;\n        Action release=breakLoop();")
    src=src.replace("            std::cout << action.k;","""            if(!forced && !confined && decoy.hub>=0 && decoy.armed &&
               std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==decoy.hub;}))probe=decoy.hub;
            std::cout << action.k;""")
if "trip" in variant:
    code=(root/"logs/tripwire.inc").read_text(encoding="utf-8").replace("TRIP_START",sys.argv[2]).replace("TRIP_IDLE",sys.argv[3])
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action release=breakLoop();","        Action net;\n        if(tripwire(net))return net;\n        Action release=breakLoop();")
    src=src.replace("            std::cout << action.k;","""            if(!forced && !confined && trigger.center>=0 && trigger.armedAt &&
               std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==trigger.center;}))
                probe=trigger.center;
            std::cout << action.k;""")
if "steer" in variant:
    code=(root/"logs/steer.inc").read_text(encoding="utf-8")
    for symbol,number in zip(["STEER_END","STEER_RAD","STEER_WEIGHT"],sys.argv[2:],strict=True):
        code=code.replace(symbol,number)
    src=src.replace("public:\n    void play()",code+"\npublic:\n    void play()")
    src=src.replace("forced ? forced->probe : chooseProbe(events)","forced ? forced->probe : steerProbe(events)")
if "delta" in variant:
    start=src.index("        uint64_t old=signature;",src.index("    bool allowsSetup(int p)"))
    end=src.index("        cached.checkBoard=old;",start)
    src=src[:start]+"""        uint64_t old=signature;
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
"""+src[end:]
(root / "agents/submissions" / (variant+".cpp")).parent.mkdir(exist_ok=True)
if "press" in variant:
    vals = list(map(float,sys.argv[2:])) or [3.5,1.0,1.4,.42,3.5]
    code = (root / "logs/pressure.inc").read_text(encoding="utf-8")
    for token,val in zip(["PRESS_PRIME","PRESS_LINK","PRESS_HEAT","PRESS_RAD","PRESS_BAN"],vals,strict=True):
        code=code.replace(token,str(val))
    src=src.replace("    void outline(",code+"\n    void outline(")
    src=src.replace("        Action trapRoom;", "        Action press=pressure();\n        if(press.k)return press;\n        Action trapRoom;")
    src=src.replace("            velX =","            pressDwell=.9*pressDwell+.1*(distance(belief[0].p,cellId(1,0,0))<=8);\n            velX =")
if "divide" in variant:
    code = (root / "logs/divide.inc").read_text(encoding="utf-8")
    if "greedy" in variant:
        start = code.index("                auto a=partition(cell[first]")
        end = code.index("                return true;",start)
        code = code[:start]+"""                (void)first;
                plan->axis=cut.axis;plan->level=cut.level;plan->placements=set;
                return !set.empty();
"""+code[end+len("                return true;"):]
        idx=code.index("            auto next=lo>=")
        end=code.index("        }",idx)
        code=code[:idx]+"""            int flank=lo<.5;
            int axis=district->axis,level=district->level;
            district.reset();
            vector<int> subset;vector<Edge> edges;
            for(int x=cx(districtAnchor)-districtRadius;x<=cx(districtAnchor)+districtRadius;++x)
                for(int y=cy(districtAnchor)-districtRadius;y<=cy(districtAnchor)+districtRadius;++y)for(int bit:{0,1}) {
                    int p=cellId(x,y,bit);
                    if(distance(p,districtAnchor)>districtRadius || board[p].occupied || !board.prime(p) ||
                       (projection(p,axis)>level)!=flank)continue;
                    subset.push_back(p);
                    board.moves(p,[&](int q){
                        if(q>p && distance(q,districtAnchor)<=districtRadius && board.prime(q) &&
                          (projection(q,axis)>level)==flank)edges.emplace_back(p,q);
                    });
                }
            districtFuel=6000;
            if(!edges.empty())district=partition(subset,edges);
            if(!district)return false;
"""+code[end:]
    src = src.replace("    void outline(", code + "\n    void outline(")
    src = src.replace("        Action trapRoom;", "        Action cut;\n        if(useDistrict(cut))return cut;\n        Action trapRoom;")
if "bait" in variant:
    code = (root / "logs/bait.inc").read_text(encoding="utf-8")
    src = src.replace("    void outline(", code + "\n    void outline(")
    src = src.replace("        Action trapRoom;", "        Action lure;\n        if(useBait(lure))return lure;\n        Action trapRoom;")
    src = src.replace("            if(!forced && !confined && gateSince", """            if(!forced && !confined && bait.target>=0 && bait.readyAt) {
                int aim=bait.inside[turn%bait.inside.size()];
                if(std::any_of(events.begin(),events.end(),[&](const auto& e){return e.p==aim;}))probe=aim;
            }
            if(!forced && !confined && gateSince""")
(root / "agents/submissions" / (variant+".cpp")).write_text(src, encoding="utf-8")
