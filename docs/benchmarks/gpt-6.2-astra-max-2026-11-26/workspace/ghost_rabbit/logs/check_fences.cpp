#define main contestant_entry
#include "../../submissions/ghost_rabbit.cpp"
#undef main
#include <cstdlib>
#include <sstream>
using namespace rabbit;
int size(const Chamber* n) {
    return n?1+size(n->lower.get())+size(n->upper.get()):0;
}
void emit(const Chamber* c,std::ostream& sink) {
    sink<<c->axis<<' '<<c->level<<' '<<c->placements.size();
    for(int p:c->placements) sink<<' '<<p;
    sink<<' ';
    if(c->axis>=0) {emit(c->lower.get(),sink);emit(c->upper.get(),sink);}
}
int main(int argc,char** argv) {
    Board b; Fences f(b);
    int x=argc>1?std::atoi(argv[1]):1,y=argc>2?std::atoi(argv[2]):0;
    int bit=argc>3?std::atoi(argv[3]):0;
    int start=argc>4?std::atoi(argv[4]):2,end=argc>5?std::atoi(argv[5]):8;
    int work=argc>6?std::atoi(argv[6]):50000;
    for(int r=start;r<=end;r++) {
        auto t=std::chrono::steady_clock::now();
        int center=cellId(x,y,bit);
        auto cage=f.design(center,r,work,2000,argc<=8);
        auto dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
        std::cout<<x<<' '<<y<<' '<<bit<<' '<<r<<' '<<cage.walls.size()<<' '<<size(cage.interior.get())<<' '<<dt<<std::endl;
        if(cage.interior && argc>7){
            std::cout<<"POLICY "<<center<<' '<<r<<' '<<cage.walls.size();
            for(int p:cage.walls)std::cout<<' '<<p;
            std::cout<<' ';emit(cage.interior.get(),std::cout);std::cout<<std::endl;
        }
    }
}
