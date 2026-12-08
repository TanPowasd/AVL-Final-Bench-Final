// Independent enumeration for inputs in which deadlines 1..10 prescribe
// the complete top ten and every one of those owners starts outside its goal.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <tuple>
#include <vector>
using namespace std;
int main() {
    int n,m,c; if(scanf("%d%d%d",&n,&m,&c)!=3)return 1;
    vector<int> r(n+1),owner(10);
    for(int i=1;i<=n;++i){scanf("%d",&r[i]);if(r[i]<=10)owner[r[i]-1]=i;}
    vector<tuple<int,int,int>> h(m);
    int T=0;
    for(auto &z:h){int u,s,t;scanf("%d%d%d",&u,&s,&t);z={-s,t,u};T=max(T,t);}
    sort(h.begin(),h.end());
    int as[10],at[10];
    for(int i=0;i<10;++i){
        auto iter=find_if(h.begin(),h.end(),[&](auto z){return get<2>(z)==owner[i];});
        if(iter-h.begin()<=i)return 2;
        as[i]=-get<0>(*iter);at[i]=get<1>(*iter);
    }
    array<int,10> order,time,score,exps;
    iota(order.begin(),order.end(),0);
    vector<int> best{2100000000};
    do {
        for(int j=0;j<10;++j)time[order[j]]=j;
        score[9]=-get<0>(h[0])+1;
        for(int k=8;k>=0;--k)score[k]=score[k+1]+(time[k]>time[k+1]);
        if(score[0]>1000000000)continue;
        bool drop=false;
        for(int j=0;j<10;++j){
            int k=order[j],bs,bt;
            if(k>=j){bs=-get<0>(h[k-j]);bt=get<1>(h[k-j]);}
            else {
                int i=0,count=0;
                for(;i<10;++i)if(time[i]<j && count++==k)break;
                bs=score[i];bt=T+1+time[i];
            }
            exps[j]=bs-as[k]+abs(bt-at[k]);
            if(exps[j]>best[0]){drop=true;break;}
        }
        if(drop)continue;
        sort(exps.begin(),exps.end());
        vector<int> bits;
        for(int e:exps) {
            auto it=lower_bound(bits.begin(),bits.end(),e);
            while(it!=bits.end() && *it==e){it=bits.erase(it);++e;}
            bits.insert(it,e);
        }
        reverse(bits.begin(),bits.end());best=min(best,bits);
    }while(next_permutation(order.begin(),order.end()));
    int answer=0;const int mod=1000000007;
    for(int e:best){long long a=2,p=1;for(;e;e>>=1,a=a*a%mod)if(e&1)p=p*a%mod;answer=(answer+p)%mod;}
    printf("%d\n",answer);
}
