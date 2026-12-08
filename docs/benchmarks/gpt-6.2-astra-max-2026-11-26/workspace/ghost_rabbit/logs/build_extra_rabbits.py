from pathlib import Path

folder = Path(__file__).resolve().parent
src = (folder / "stress_rabbit.cpp").read_text(encoding="utf-8")
src = src.replace('if(mode=="sprint") local=', '''if(mode=="orbit") {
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
        } else if(mode=="sprint") local=''')
src = src.replace('if(mode=="wander" && turn%13==0)',
                  'if((mode=="wander" && turn%13==0) || (mode=="switchback" && turn%61==0) || (mode=="sentinel" && turn%43==0))')
src = src.replace('mode=="shadow" || mode=="shelter";',
                  'mode=="shadow" || mode=="shelter" || mode=="switchback" || mode=="sentinel";')
src = src.replace('quantum?4.5*std::log', 'quantum?(mode=="sentinel"?6.8:5.6)*std::log')
(folder / "extra_rabbits.cpp").write_text(src, encoding="utf-8")
