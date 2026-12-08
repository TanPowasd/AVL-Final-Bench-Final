#include <random>
#include <iostream>
#include <set>
#define main submitted_main
#include "../../submissions/minimum_effort.cpp"
#undef main

int main() {
    std::mt19937 rng(80563);
    for (int trial=0; trial<30000; ++trial) {
        int n=1+rng()%6, width=1+rng()%6;
        std::vector<Bounds> v(1,{0,0,0});
        for (int i=1;i<=n;++i) {
            int p=i>1 && rng()%3 ? i-1 : 0;
            int hi=1+rng()%width;
            if(p) hi=std::min(hi,v[p].hi);
            v.push_back({int(rng()%(hi+1)),hi,p});
        }
        for(int i=n;i>0;--i) if(v[i].prev)
            v[v[i].prev].lo=std::max(v[v[i].prev].lo,v[i].lo);
        std::vector<Term> terms;
        for(int j=1+rng()%13; j;--j)
            terms.push_back({int(rng()%(n+1)),int(rng()%(n+1)),int(8+rng()%24)});
        unsigned long long best=~0ull;
        std::vector<int> x(n+1);
        auto visit=[&](auto &&self,int i)->void {
            if(i<=n) {
                int hi=v[i].prev ? std::min(v[i].hi,x[v[i].prev]) : v[i].hi;
                for(x[i]=v[i].lo;x[i]<=hi;++x[i]) self(self,i+1);
            } else {
                unsigned long long val=0;
                for(auto e:terms) val+=1ull<<exponentAt(e,x);
                best=std::min(best,val);
            }
        };
        visit(visit,1);
        unsigned long long got=0;
        for(auto e:optimize(v,terms)) got+=1ull<<e;
        if(best!=got) {
            std::cerr<<"Mismatch "<<trial<<" "<<best<<" "<<got<<"\n";
            for(auto a:v) std::cerr<<a.lo<<" "<<a.hi<<" "<<a.prev<<"\n";
            for(auto e:terms) std::cerr<<e.plus<<" "<<e.minus<<" "<<e.base<<"\n";
            return 1;
        }
    }
    std::cout<<"30000 bounded graph objectives matched independent enumeration.\n";
    for (int trial=0;trial<6000;++trial) {
        int n=2+rng()%5;
        std::vector<Bounds> v(1,{0,0,0});
        for (int i=1;i<=n;++i) v.push_back({0,3,i>1 && rng()%2 ? i-1 : 0});
        std::vector<Term> terms;
        if (trial%2==0) {
            for(int i=n;i>=0;--i) terms.push_back({i,(i+1)%(n+1),int(10+rng()%90)});
        } else {
            for(int j=0;j<n+5;++j)
                terms.push_back({int(rng()%(n+1)),int(rng()%(n+1)),int(15+rng()%90+(rng()%3)*400000000)});
        }
        auto normalize=[](const std::vector<int>& exps) {
            std::set<int> bits;
            for(int e:exps) { while(bits.erase(e)) ++e; bits.insert(e); }
            return std::vector<int>(bits.rbegin(),bits.rend());
        };
        std::vector<int> x(n+1), best{2100000000};
        auto visit=[&](auto&&self,int i)->void {
            if(i<=n) {
                int hi=v[i].prev ? x[v[i].prev] : 3;
                for(x[i]=0;x[i]<=hi;++x[i]) self(self,i+1);
            } else {
                std::vector<int> exps;
                for(auto e:terms) exps.push_back(exponentAt(e,x));
                best=std::min(best,normalize(exps));
            }
        };
        visit(visit,1);
        if (normalize(optimize(v,terms))!=best) {
            std::cerr<<"Sparse or path mismatch "<<trial<<"\n"; return 1;
        }
    }
    std::cout<<"6000 path or separated-exponent objectives matched sparse exhaustive sums.\n";
    for(int trial=0;trial<180;++trial) {
        int n=24+rng()%32, width=2+(trial%7==0);
        std::vector<Bounds> v(1,{0,0,0});
        std::vector<Term> terms;
        auto price=[&](){return int(10+(rng()%14)+400000000*(rng()%3));};
        for(int i=1;i<=n;++i) {
            v.push_back({0,width,i-1});
            terms.push_back({i,0,price()});terms.push_back({0,i,price()});
            if(i>1)terms.push_back({1+int(rng()%(i-1)),i,price()});
        }
        using Sum=std::array<unsigned long long,3>;
        auto plus=[](Sum &s,int e){s[2-e/400000000]+=1ull<<(e%400000000);};
        std::vector<int> x(n+1);
        Sum best{~0ull,~0ull,~0ull};
        auto visit=[&](auto&&self,int i)->void {
            if(i>n) {
                Sum val{};for(auto e:terms)plus(val,exponentAt(e,x));best=std::min(best,val);
            } else for(x[i]=0;x[i]<=(i==1?width:x[i-1]);++x[i]) self(self,i+1);
        };
        visit(visit,1);
        Sum got{};for(int e:optimize(v,terms))plus(got,e);
        if(got!=best){std::cerr<<"Large ordered mismatch "<<trial<<"\n";return 1;}
    }
    std::cout<<"180 larger ordered graphs matched complete enumeration.\n";
}
