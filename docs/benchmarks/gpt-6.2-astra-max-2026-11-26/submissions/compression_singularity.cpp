#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;
namespace {

string best;
string shorten(const string& s) {
    string out;
    out.reserve(s.size());
    vector<int> flips;
    for (size_t i=0;i<s.size();) {
        if (s[i]=='.' || s[i]=='[' || s[i]==']') {out+=s[i++];continue;}
        int end=0;flips.clear();
        while (i<s.size() && (s[i]=='<' || s[i]=='>' || s[i]=='+')) {
            if (s[i]=='+') flips.push_back(end);
            else end+=s[i]=='>'?1:-1;
            ++i;
        }
        sort(flips.begin(),flips.end());
        size_t keep=0;
        for (size_t k=0;k<flips.size();) {
            size_t j=k+1;while (j<flips.size() && flips[j]==flips[k]) ++j;
            if ((j-k)%2) flips[keep++]=flips[k];
            k=j;
        }
        flips.resize(keep);
        if (end<0) reverse(flips.begin(),flips.end());
        int pos=0;
        auto go=[&](int x){out.append(abs(x-pos),x<pos?'<':'>');pos=x;};
        for (int x:flips) {go(x);out+='+';}
        go(end);
    }
    // After the final output-producing top-level instruction the machine
    // can halt immediately, including after an output-producing loop.
    int depth=0;size_t last=0;bool prints=false;
    for (size_t i=0;i<out.size();++i) {
        if (out[i]=='[') {if (!depth) prints=false;++depth;}
        if (out[i]=='.') {if (!depth) last=i+1;else prints=true;}
        if (out[i]==']' && --depth==0 && prints) last=i+1;
    }
    out.resize(last);
    return out;
}
void offer(string p) {
    if (p.size()<200000) p=shorten(p);
    if (!p.empty() && p.size() < best.size()) best = move(p);
}
string motion(int d) { return string(abs(d), d < 0 ? '<' : '>'); }
string mirror(string s) {
    for (char &c : s) {
        if (c == '>') c = '<';
        else if (c == '<') c = '>';
    }
    return s;
}
string literal(const string& s, int current = 0) {
    string p;
    for (char c : s) {
        int b = c - '0';
        if (b != current) p += '+';
        p += '.';
        current = b;
    }
    return p;
}

struct Tape {
    string p;
    int pos = 0;
    void go(int x) { p += motion(x-pos); pos=x; }
    void flip(int x) { go(x); p+='+'; }
    void consume(int src, int dst) {
        go(src); p+="[+"; flip(dst); go(src); p+=']';
    }
    void copyXor(int src, int dst, int tmp) {
        go(src); p+="[+"; flip(dst); flip(tmp); go(src); p+=']';
        consume(tmp,src);
    }
};

// Starting at 0 on blank tape, write n marks at 0,s,... and finish on
// the last mark. A sliding binary counter retires one tape cell per tick.
string rail(int n, int s,bool mark=true) {
    if (n<=0) return "";
    string direct;
    if (n <= 256) {
        if (!mark) direct=motion(n*s);
        else {
            direct="+";
            for (int i=1;i<n;++i) direct+=motion(s)+"+";
        }
    }
    int k = bit_width(unsigned(n));
    int initial = (1<<k)-n;
    Tape a;
    for (int j=0;j<k;++j) {
        if (initial>>j&1) a.flip(s*j);
        a.flip(s*j+1);
    }
    // Between ticks the head is on any set delimiter of the moving frame.
    string right=motion(s), left=motion(-s);
    a.p+="[["+right+"]+"+left+"[<[+"+right+"+"+left+"]"+motion(1-s)+"]";
    // Now at x+1-s. The shifted-out data cell becomes a permanent mark.
    a.p+=motion(s-1)+(mark?"+>+":">+")+motion(s-1)+"[+"+right+"]+>]";
    // The overflow bit is the only surviving data bit in the counter.
    a.p+="<+"+motion(1-s)+"[+"+left+"]"+(mark?"<":motion(s-1));
    return !direct.empty() && direct.size()<=a.p.size() ? direct : a.p;
}

// The body starts and finishes at zero and uses only nonnegative cells.
// A delimiter lane returns the head from an arbitrary carry position.
string timesFixed(int n, const string& body, bool backHome=false) {
    if (!n) return "";
    if (n==1) return body;
    int k = bit_width(unsigned(n-1));
    int init=(1<<k)-n;
    Tape t;
    for (int j=0;j<k;++j) {
        if (init>>j&1) t.flip(-2-2*j);
        t.flip(-3-2*j);
    }
    t.p+="[[>>]>"+body+"<<[+<<]+<]";
    if (backHome) t.p+=">+>[+>>]>";
    if (body.size()*n<t.p.size()) {
        string p;
        for (int j=0;j<n;++j) p+=body;
        return p;
    }
    return t.p;
}

void periodic(const string& s) {
    vector<int> prefix(s.size());
    for (size_t i=1;i<s.size();++i) {
        int j=prefix[i-1];
        while (j && s[i]!=s[j]) j=prefix[j-1];
        prefix[i]=j+(s[i]==s[j]);
    }
    int period=int(s.size())-prefix.back();
    int n=s.size()/period;
    if (n<2) return;
    string pattern=s.substr(0,period), tail=s.substr(n*period);
    string body=literal(pattern);
    if (pattern.back()=='1') body+='+';
    offer(timesFixed(n,body,!tail.empty())+literal(tail));
    // Unary loop whose current cell is both the counter and the output.
    string markBody=literal(pattern,1);
    if (pattern.back()=='1') markBody+='+';
    string t=rail(n,2)+"["+markBody+"<<]"+literal(tail);
    offer(move(t));
    if (n<160) {
        string m="+";
        for (int i=1;i<n;++i) m+=">+";
        offer(m+"["+markBody+"<]"+literal(tail));
    }
}

// A few exceptional bits in an otherwise constant signal should cost
// logarithmically in the lengths of their intervening runs.
void longRuns(const string& s) {
    string p;
    int old=0,plain=0;
    for (int i=0;i<int(s.size());) {
        int j=i+1;
        while (j<int(s.size()) && s[i]==s[j]) ++j;
        if (j-i>=40) {
            p+=literal(s.substr(plain,i-plain),old);
            if (i) old=s[i-1]-'0';
            if (old!=s[i]-'0') p+='+';
            old=s[i]-'0';
            p+=timesFixed(j-i,".",j<int(s.size()));
            plain=j;
        }
        i=j;
    }
    if (plain) offer(p+literal(s.substr(plain),old));
}

// Recover a short period from intact windows. Emit the unusual blocks
// literally and count repetitions between them, keeping the tape reusable.
bool patchedPeriod(const string& s) {
    int n=s.size(),window=min(8192,n/3);
    if (window<64) return false;
    vector<string> tried;
    bool found=false;
    for (int start:{0,(n-window)/2,n-window}) {
        vector<int> pi(window);
        for (int i=1;i<window;++i) {
            int j=pi[i-1];
            while (j && s[start+i]!=s[start+j]) j=pi[j-1];
            pi[i]=j+(s[start+i]==s[start+j]);
        }
        int p=window-pi.back();
        if (3*p>window) continue;
        string word(p,'0');
        for (int i=0;i<p;++i) word[(start+i)%p]=s[start+i];
        if (find(tried.begin(),tried.end(),word)!=tried.end()) continue;
        tried.push_back(word);
        vector<int> bad;
        int full=n/p;
        for (int b=0;b<full && bad.size()<=32;++b)
            if (s.compare(b*p,p,word)!=0) bad.push_back(b);
        if (bad.size()>32) continue;
        string body=literal(word),code;
        if (word.back()=='1') body+='+';
        int from=0;
        for (int block:bad) {
            code+=timesFixed(block-from,body,true);
            code+=literal(s.substr(block*p,p));
            if (s[(block+1)*p-1]=='1') code+='+';
            from=block+1;
        }
        code+=timesFixed(full-from,body,n%p!=0);
        code+=literal(s.substr(full*p));
        offer(move(code));
        if (best.size()<3000) found=true;
    }
    return found;
}

// Berlekamp-Massey over GF(2), followed by an independent whole-stream check.
void linearFeedback(const string& s) {
    constexpr int cap=480;
    int sample=min<int>(s.size(),cap*2+64);
    vector<int> c(sample+1), b(sample+1);
    c[0]=b[0]=1;
    int d=0, since=1;
    for (int i=0;i<sample;++i) {
        int x=s[i]-'0';
        for (int j=1;j<=d;++j) x^=c[j] & (s[i-j]-'0');
        if (!x) { ++since; continue; }
        auto old=c;
        for (int j=since;j<=sample;++j) c[j]^=b[j-since];
        if (2*d<=i) {
            d=i+1-d; b=move(old); since=1;
            if (d>cap) return;
        } else ++since;
    }
    if (!d || int(s.size())<2*d+10) return;
    vector<int> taps;
    for (int j=1;j<=d;++j) if (c[j]) taps.push_back(j);
    // Use 64 bits in parallel to check every inferred equation.
    vector<uint64_t> words((s.size()+63)/64+1);
    for (size_t i=0;i<s.size();++i) words[i/64]|=uint64_t(s[i]-'0')<<(i%64);
    auto word=[&](size_t i) {
        uint64_t v=words[i/64]>>(i%64);
        if (i%64) v|=words[i/64+1]<<(64-i%64);
        return v;
    };
    for (int i=d;i<int(s.size());i+=64) {
        uint64_t dif=word(i);
        for (int lag:taps) dif^=word(i-lag);
        int left=int(s.size())-i;
        if (left<64) dif&=(uint64_t(1)<<left)-1;
        if (dif) return;
    }
    // Transposed recurrence. Each 1 toggles its future contributions once.
    Tape t;
    t.p=mirror(rail(s.size(),2));
    for (int i=0;i<d;++i) {
        int x=s[i]-'0';
        for (int lag:taps) if (i>=lag) x^=s[i-lag]-'0';
        if (x) t.flip(2*i+1);
    }
    t.go(0);
    t.p+="[>.[+";
    t.pos=1;
    for (int lag:taps) t.flip(1+2*lag);
    t.go(1); t.p+="]>]";
    offer(move(t.p));
    // For shorter registers, keeping the state stationary needs no long
    // output rail. Shift it on a marked return path after handling a bit.
    Tape fixed;
    for (int i=0;i<d;++i) {
        int val=s[i]-'0';
        for (int j:taps) if (j<=i) val^=s[i-j]-'0';
        if (val) fixed.flip(2*i+1);
        fixed.flip(2*i+2);
    }
    fixed.go(2*d);fixed.p+="[<<]";fixed.pos=0;
    Tape tick;
    tick.go(1);tick.p+=".[+";
    for (int j:taps) tick.flip(1+2*j);
    // Walk back via the delimiter lane.
    tick.go(2*d);tick.p+="[<<]>]";tick.pos=1;
    tick.p+=">[>[+<<+>>]>]<<[<<]";
    offer(fixed.p+timesFixed(s.size(),tick.p));
}

// Reading the binary expansion of a fraction backwards divides a residue
// by two modulo an odd denominator. The low bit decides whether to add it.
void fractionCode(int n, uint64_t modulus, uint64_t state, bool reverseOutput) {
    const int stride=3;
    Tape t;
    t.p=mirror(rail(n,stride));
    for (int j=0;state>>j;++j) if (state>>j&1) t.flip(1+stride*j);
    t.go(0);t.p+="[>";t.pos=1;
    if (!reverseOutput) t.p+='.';
    t.p+="[+";
    uint64_t add=(modulus+1)/2;
    for (int j=0;add>>j;++j) if (add>>j&1) {
        t.go(1+stride*(j+1));
        t.p+="[+>+>>]+<<[+<<<]>>";
    }
    if (reverseOutput) t.flip(2);
    t.go(1);t.p+="]>>]";
    if (reverseOutput) t.p+="<<<[>>.<<<<<]";
    offer(move(t.p));
    if (reverseOutput) return;
    // In stationary form the addend is stored once alongside the state.
    int d=bit_width(modulus);
    Tape fixed;
    // Home 0, branch flag 1. Digit i has marker 4+4i followed by its
    // current bit, constant bit and temporary carry mark.
    for (int i=0;i<d;++i) {
        int x=4+4*i;
        fixed.flip(x);
        if (state>>i&1) fixed.flip(x+1);
        if (add>>i&1) fixed.flip(x+2);
    }
    fixed.go(4*d);fixed.p+="[<<<<]";
    Tape step;
    step.go(5);step.p+='.';step.consume(5,1);
    step.go(4);step.p+="[>>>>>[+<<<<+>>>>]<]<<<<[<<<<]";step.pos=0;
    step.go(1);step.p+="[+";step.go(4);
    step.p+="[>>[+<[+>>+>>]+<<[+<<<<]>>>>+<]>[+<+>]>]<<<<[<<<<]>]";
    step.pos=1;step.go(0);
    offer(fixed.p+timesFixed(n,step.p));
}
void fractions(const string& s,bool reverseOutput) {
    int n=s.size();
    if (n<150) return;
    auto digit=[&](int i){return s[reverseOutput ? i : n-1-i]-'0';};
    using U128=__uint128_t;
    U128 x=0,y=U128(1)<<120;
    for (int i=0;i<120;++i) x=x*2+digit(i);
    U128 pm=1,p=0,qm=0,q=1;
    // Skip the integer term (zero).
    while (x) {
        U128 a=y/x,rem=y%x;
        U128 pn=a*p+pm,qn=a*q+qm;
        if (qn>=(U128(1)<<57)) break;
        pm=p;p=pn;qm=q;q=qn;
        y=x;x=rem;
        if (!(q&1) || p>=q) continue;
        uint64_t m=q,r=p;
        int i=0;
        for (;i<n;++i) {
            r*=2;
            int bit=r>=m;
            if (bit!=digit(i)) break;
            if (bit) r-=m;
        }
        if (i==n) {fractionCode(n,m,r,reverseOutput);return;}
    }
}

// Short binary recurrence including its constant coefficient (bit zero).
uint64_t shortBM(const string& s,int limit=58) {
    uint64_t c=1,b=1,hist=0;
    int deg=0,shift=1;
    for (int i=0;i<int(s.size());++i) {
        hist=hist*2+(s[i]-'0');
        if (__builtin_parityll(c&hist)) {
            uint64_t before=c;
            if (shift>63 || (b && bit_width(b)+shift>64)) return 0;
            c^=b<<shift;
            if (2*deg<=i) {
                deg=i+1-deg;b=before;shift=0;
                if (deg>limit) return 0;
            }
        }
        ++shift;
    }
    return c;
}
bool fitsShort(const string& s,uint64_t poly) {
    if (!poly) return false;
    int d=bit_width(poly)-1;
    uint64_t window=0;
    for (int i=0;i<int(s.size());++i) {
        window=window*2+(s[i]-'0');
        if (i>=d && __builtin_parityll(poly&window)) return false;
    }
    return true;
}
struct Register {
    uint64_t poly;
    int base,degree;
};
// Shortest head motions through the known delimiter lanes of fixed registers.
struct RegisterTape : Tape {
    vector<vector<string>> paths;
    explicit RegisterTape(const vector<Register>& regs) {
        int end=regs.back().base+2*regs.back().degree+4;
        vector<int> marks(end);
        for (const auto& r:regs) for (int j=0;j<r.degree;++j) marks[r.base+2*j+1]=1;
        paths.resize(end,vector<string>(end));
        for (int src=0;src<end;++src) {
            vector<int> dist(end,100000);
            priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> q;
            dist[src]=0;q.emplace(0,src);
            while (!q.empty()) {
                auto [d,v]=q.top();q.pop();
                if (d!=dist[v]) continue;
                auto edge=[&](int u,const string& code){
                    if (u<0 || u>=end || d+int(code.size())>=dist[u]) return;
                    dist[u]=d+code.size();paths[src][u]=paths[src][v]+code;q.emplace(dist[u],u);
                };
                edge(v-1,"<");edge(v+1,">");
                if (marks[v]) for (int sign:{-1,1}) {
                    int u=v;
                    while (u>=0 && u<end && marks[u]) u+=2*sign;
                    edge(u,sign<0?"[<<]":"[>>]");
                }
            }
        }
    }
    void jump(int x){p+=paths[pos][x];pos=x;}
    void toggle(int x){jump(x);p+='+';}
    void tick(const Register& r,int output) {
        jump(r.base);p+="[+";
        toggle(output);
        for (int i=1;i<=r.degree;++i) if (r.poly>>i&1) toggle(r.base+2*i);
        jump(r.base);p+=']';
        jump(r.base+1);
        p+="[>[+<<+>>]>]";pos=r.base+2*r.degree+1;
    }
};
void clockCode(const string& s, const array<string,3>& streams,const array<uint64_t,3>& polys) {
    // Register zero clocks exactly one of the other two registers. Each
    // data register yields changes to the output bit at its own clock rate.
    vector<Register> regs;
    Tape init;
    if (s[0]=='1') init.flip(0);
    int base=4;
    for (int k=0;k<3;++k) {
        int d=bit_width(polys[k])-1;
        if (d<=0 || int(streams[k].size())<d) return;
        regs.push_back({polys[k],base,d});
        uint64_t window=0;
        for (int j=0;j<d;++j) {
            window=window*2+(streams[k][j]-'0');
            if (__builtin_parityll(window&polys[k])) init.flip(base+2*j);
            init.flip(base+2*j+1);
        }
        base+=2*d+4;
    }
    RegisterTape t(regs);
    t.pos=init.pos;t.jump(0);init.p+=t.p;t.p.clear();
    t.p+='.';t.toggle(2); // default branch
    t.tick(regs[0],1);
    t.jump(1);t.p+="[+";t.toggle(2);t.tick(regs[2],0);t.jump(1);t.p+=']';
    t.jump(2);t.p+="[+";t.tick(regs[1],0);t.jump(2);t.p+=']';
    t.jump(0);
    offer(init.p+timesFixed(s.size(),t.p));
}
bool clockGroups(const string& s,const string& differences,int period,uint64_t firstPoly) {
    string selector(period,'0');
    int m=differences.size();
    int degree=bit_width(firstPoly)-1;
    if (degree<2) return false;
    array<string,3> seq;
    int other=0;
    for (int j=0;j<period;++j) {
        uint64_t history=0;
        for (int i=j,k=0;i<m && k<degree+38;i+=period,++k) {
            history=2*history+(differences[i]-'0');
            if (k>=degree && __builtin_parityll(firstPoly&history)) {
                selector[j]='1';++other;break;
            }
        }
    }
    if (!other || other==period) return false;
    uint64_t cp=0;
    for (int invert=0;invert<2;++invert) {
        if (invert) for (char &v:selector) v^=1;
        string repeated=selector+selector;
        uint64_t trial=shortBM(repeated.substr(0,160));
        if (trial && fitsShort(repeated,trial) &&
            (!cp || bit_width(trial)+popcount(trial)<bit_width(cp)+popcount(cp))) {
            seq[0]=selector;cp=trial;
        }
    }
    // A short column from the other register can satisfy all the sampled
    // equations by chance. Fit a cyclic clock to an unambiguous window.
    // A disproved column is certain, whereas a passing column can change.
    if (!cp && m/period-degree<=13 && other>period/4 && other<3*period/4) {
        for (int invert=0;invert<2 && !cp;++invert) {
            for (char& v:selector) v^=1;
            string observation=selector+selector;
            for (int probe=0;probe<24 && !cp;++probe) {
                int start=probe*period/24;
                for (int width:{40,56}) {
                    uint64_t poly=shortBM(observation.substr(start,width),22);
                    int d=poly?int(bit_width(poly))-1:0;
                    if (d<2 || 2*d+4>width) continue;
                    string proposed(period,'0');
                    uint64_t h=0;int errors=0,j=start,k=0;
                    for (;k<period+d;++k) {
                        int obs=selector[j]-'0';
                        int b=k<d ? obs : __builtin_parityll(h&(poly>>1));
                        if (b!=obs && (obs!=invert || ++errors>period/8)) break;
                        if (k<period) proposed[j]='0'+b;
                        else if (proposed[j]!='0'+b) break;
                        h=h*2+b;
                        if (++j==period) j=0;
                    }
                    if (k==period+d) {cp=poly;seq[0]=move(proposed);break;}
                }
            }
        }
    }
    if (!cp) return false;
    for (int i=0,j=0;i<m;++i) {
        seq[1+seq[0][j]-'0']+=differences[i];
        if (++j==period) j=0;
    }
    array<uint64_t,3> poly={cp,0,0};
    for (int k:{1,2}) {
        poly[k]=shortBM(seq[k].substr(0,160));
        if (!fitsShort(seq[k],poly[k]) || poly[k]<3) return false;
    }
    clockCode(s,seq,poly);
    return true;
}
void clocked(const string& s) {
    if (s.size()<1000) return;
    string dif(s.size()-1,'0');
    for (size_t i=0;i<dif.size();++i) dif[i]+=s[i]!=s[i+1];
    vector<int> periods;
    for (int k=3;k<=15;++k) for (int delta:{-1,0,1}) periods.push_back((1<<k)+delta);
    for (int k=4;k<=14;++k) {
        int mersenne=(1<<k)-1;
        for (int mult:{2,4,8}) if (mersenne*mult<=32768) periods.push_back(mersenne*mult);
        for (int q=3;q<=15;q+=2) if (mersenne%q==0 && mersenne/q>512) periods.push_back(mersenne/q);
    }
    for (int p=3;p<=512;++p) periods.push_back(p);
    vector<bool> visited(32770);
    for (int p:periods) {
        if (visited[p]) continue;
        visited[p]=true;
        int rows=dif.size()/p;
        if (rows<15) continue;
        vector<uint64_t> candidates;
        for (int probe=0;probe<5;++probe) {
            int j=(probe*67)%p;
            string col;
            for (int i=j;i<int(dif.size()) && col.size()<120;i+=p) col+=dif[i];
            uint64_t c=shortBM(col);
            if (c && bit_width(c)>=4 && int(bit_width(c))*2+5<=int(col.size()))
                candidates.push_back(c);
        }
        sort(candidates.begin(),candidates.end());
        for (size_t j=1;j<candidates.size();++j) if (candidates[j]==candidates[j-1]) {
            if (clockGroups(s,dif,p,candidates[j])) return;
            while (j+1<candidates.size() && candidates[j+1]==candidates[j]) ++j;
        }
        // For a long clock period a single column may be too short for
        // Berlekamp-Massey. Several columns clocked by the same register
        // still supply independent equations for its one connection polynomial.
        unsigned odd=unsigned(p)>>countr_zero(unsigned(p));
        if (rows<18 || rows>75 || !has_single_bit(odd+1)) continue;
        uint32_t rng=71328419;
        auto draw=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng%p;};
        for (int d=max(5,(rows-8)/2);d<=min(30,rows-4);++d) {
            int need=(d+6+rows-d-1)/(rows-d);
            if (need>6) continue;
            for (int attempt=0;attempt<32*need;++attempt) {
                array<uint64_t,32> piv{};
                bool ok=true;int rank=0;
                for (int sample=0;sample<need && ok;++sample) {
                    int j=draw();uint64_t h=0;
                    for (int k=0;k<rows;++k) {
                        h=(h*2+(dif[k*p+j]-'0'))&((uint64_t(1)<<(d+1))-1);
                        if (k<d) continue;
                        uint64_t v=h;
                        while (v>1) {
                            int bit=bit_width(v)-1;
                            if (!piv[bit]) {piv[bit]=v;++rank;v=0;break;}
                            v^=piv[bit];
                        }
                        if (v) {ok=false;break;}
                    }
                }
                if (!ok || rank!=d) continue;
                uint64_t poly=1;
                for (int k=1;k<=d;++k) if (__builtin_parityll(poly&piv[k])) poly|=uint64_t(1)<<k;
                if (!(poly>>d)) continue;
                int hits=0;
                for (int k=0;k<28;++k) {
                    int j=draw();uint64_t h=0;bool match=true;
                    for (int t=0;t<rows;++t) {
                        h=h*2+(dif[t*p+j]-'0');
                        if (t>=d && __builtin_parityll(poly&h)) {match=false;break;}
                    }
                    hits+=match;
                }
                if (hits>=7 && clockGroups(s,dif,p,poly)) return;
            }
        }
    }
}

// Accumulate a three-input Boolean rule in algebraic normal form, with
// optional complemented inputs. Scratch cells are restored after each term.
string cellRule(int rule,int stride) {
    array<int,3> loc={stride+1,1,1-stride}; // right, center, left
    string winner;
    for (int inv=0;inv<8;++inv) {
        array<int,8> coef;
        for (int i=0;i<8;++i) coef[i]=rule>>((i^inv)&7)&1;
        for (int j=0;j<3;++j)
            for (int i=0;i<8;++i) if (i>>j&1) coef[i]^=coef[i^(1<<j)];
        Tape t;
        t.go(1);t.p+='.';
        for (int j=0;j<3;++j) if (inv>>j&1) t.flip(loc[j]);
        for (int m=0;m<8;++m) if (coef[m]) {
            vector<int> vars;
            for (int j=0;j<3;++j) if (m>>j&1) vars.push_back(loc[j]);
            for (int v:vars) {
                t.go(v); t.p+="[+"; t.flip(v+2);
            }
            t.flip(2);
            for (auto it=vars.rbegin();it!=vars.rend();++it) {
                t.go(*it);t.p+=']';
                t.consume(*it+2,*it);
            }
        }
        for (int j=0;j<3;++j) if (inv>>j&1) t.flip(loc[j]);
        t.go(stride);
        if (winner.empty() || t.p.size()<winner.size()) winner=move(t.p);
    }
    // Find a shortest XOR of signed Boolean cubes. Every cube restores
    // its inputs and returns to the new-bit cell, so their costs compose.
    vector<pair<int,string>> cubes;
    for (int use=0;use<8;++use) for (int neg=0;neg<8;++neg) {
        if (neg&~use) continue;
        vector<int> vars;
        for (int j=0;j<3;++j) if (use>>j&1) vars.push_back(j);
        int truth=0;for (int i=0;i<8;++i) if (((i^neg)&use)==use) truth|=1<<i;
        string code;
        do {
            Tape q;q.pos=2;
            for (int j:vars) {
                q.go(loc[j]);if (neg>>j&1) q.p+='+';
                q.p+="[+";q.flip(loc[j]+2);
            }
            q.flip(2);
            for (auto it=vars.rbegin();it!=vars.rend();++it) {
                int j=*it;
                q.go(loc[j]);q.p+=']';q.consume(loc[j]+2,loc[j]);
                if (neg>>j&1) q.flip(loc[j]);
            }
            q.go(2);
            if (code.empty() || q.p.size()<code.size()) code=q.p;
        } while (next_permutation(vars.begin(),vars.end()));
        cubes.emplace_back(truth,move(code));
    }
    array<int,256> distance,previous,used;
    distance.fill(100000);distance[0]=0;
    priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> todo;
    todo.emplace(0,0);
    while (!todo.empty()) {
        auto [d,x]=todo.top();todo.pop();
        if (x==rule) break;
        if (d!=distance[x]) continue;
        for (int i=0;i<int(cubes.size());++i) {
            int y=x^cubes[i].first,nd=d+cubes[i].second.size();
            if (nd<distance[y]) {
                distance[y]=nd;previous[y]=x;used[y]=i;todo.emplace(nd,y);
            }
        }
    }
    string p=">.>";
    for (int x=rule;x;x=previous[x]) p+=cubes[used[x]].second;
    p+=motion(stride-2);
    return p.size()<winner.size()?p:winner;
}

// Short trips within a row, or a scan along its fixed mark lane to an edge.
void rowGo(Tape& t,int dst,int w,int stride) {
    string path=motion(dst-t.pos);
    for (int col:{clamp(t.pos/stride,0,w-1),clamp((t.pos+stride/2)/stride,0,w-1)}) {
        for (int dir:{-1,1}) {
            int end=dir<0?-stride:w*stride;
            string trial=motion(col*stride-t.pos)+"["+motion(stride*dir)+"]"+motion(dst-end);
            if (trial.size()<path.size()) path=move(trial);
        }
    }
    t.p+=path;t.pos=dst;
}
// Temporarily remove the current column's mark. This gives both ends of
// the tape excursion a searchable delimiter, independent of the row width.
string maskedDot() {
    const int maskStart=8;
    string toEnd=">>>>[>>>>]", back="<<<<[<<<<]";
    string select=motion(maskStart)+"[>>>]>>[<<<<<[+<<<]>>>>>]<<+>";
    // From the value cell, one step left is the just-set mask delimiter.
    string toColumn="<[<<<]"+motion(3-maskStart)+back;
    string toValue=toEnd+motion(maskStart)+"[>>>]<<";
    string p="+"+toEnd+select;
    p+="[+>+<"+toColumn+">>+<<"+toValue+"]";
    p+=">[+<+>]<"+toColumn+"+";
    Tape output;
    output.copyXor(1,2,3);output.go(2);output.p+=".[+]";output.go(0);
    return p+output.p;
}
void compileCA(const string& s,int w,int rule,int boundary,const string& mask) {
    const int stride=4;
    // The iteration counter sits to the left of the left ghost column.
    Tape init;
    init.p=mirror(rail(w,stride)); // Head at the first column, marks extend right.
    for (int i=0;i<w;++i) if (s[i]=='1') {
        int from=init.pos,to=i*stride+1;
        size_t before=init.p.size();rowGo(init,to,w,stride);
        if (i-from/stride>8) {
            int start=(from/stride)*stride+2;
            string jump=motion(start-from)+rail(i-from/stride,stride,false)+"<";
            if (before+jump.size()<init.p.size()) {init.p.resize(before);init.p+=jump;}
        }
        init.p+='+';
    }
    if (!mask.empty()) {
        int start=w*stride+8;
        rowGo(init,start,w,stride);
        for (int i=0;i<int(mask.size());++i) if (mask[i]=='1') init.flip(start+3*i+1);
        init.flip(start+3*mask.size()+2);
    }
    rowGo(init,-stride,w,stride);
    Tape body; body.pos=-stride;
    auto jump=[&](int x){rowGo(body,x,w,stride);};
    auto copy=[&](int a,int b,int tmp){
        jump(a);body.p+="[+";jump(tmp);body.p+='+';jump(b);body.p+='+';jump(a);body.p+=']';
        jump(tmp);body.p+="[+";jump(a);body.p+='+';jump(tmp);body.p+=']';
    };
    int left=1-stride,right=w*stride+1;
    if (boundary==0) {
        copy((w-1)*stride+1,left,(w-1)*stride+3);
        copy(1,right,3);
    } else if (boundary==2) {
        jump(left);body.p+='+';jump(right);body.p+='+';
    }
    string update=cellRule(rule,stride);
    if (!mask.empty()) update=maskedDot()+">"+update.substr(2);
    jump(0);body.p+="["+update+"]";body.pos=w*stride;
    // Reset both ghost cells, then replace the old row on the return sweep.
    jump(right);body.p+="[+]";jump((w-1)*stride);
    body.p+="[>[+]>[+<+>]<<"+motion(-stride)+"]";body.pos=-stride;
    jump(left);body.p+="[+]";jump(-stride);
    int rows=s.size()/w,rem=s.size()%w;
    string p=init.p+timesFixed(rows,body.p,rem>0);
    if (rem) {
        // The ghost delimiter is always zero.
        string tail=s.substr(s.size()-rem);
        if (!mask.empty()) for (int j=0;j<rem;++j) tail[j]^=mask[(s.size()-rem+j)%mask.size()]-'0';
        p+=literal(tail);
    }
    offer(move(p));
}
int inferCA(const string& s,int w,int start,int edge,array<int,8> table) {
    int n=s.size();
    for (int j=start,col=0;j<n-w;++j) {
        int l=col ? s[j-1]-'0' : (edge==0 ? s[j+w-1]-'0' : edge-1);
        int r=col+1<w ? s[j+1]-'0' : (edge==0 ? s[j-w+1]-'0' : edge-1);
        int key=l*4+2*(s[j]-'0')+r, v=s[j+w]-'0';
        if (table[key]>=0 && table[key]!=v) return -1;
        table[key]=v;
        if (++col==w) col=0;
    }
    int rule=0;
    for (int k=0;k<8;++k) if (table[k]==1) rule|=1<<k;
    return rule;
}
bool cellular(const string& s,const string& mask={}) {
    int n=s.size();
    for (int w=3;w<=min(2048,n/5);++w) {
        array<int,8> table;
        table.fill(-1);
        bool ok=true;
        // Spread probes across the input. A sparse initial row alone is ambiguous.
        for (int t=0;t<192 && ok;++t) {
            int row=(uint32_t(t*7919u+17u)%(n/w-1));
            int col=1+(uint32_t(t*104729u+11u)%(w-2));
            int j=row*w+col;
            int key=4*(s[j-1]-'0')+2*(s[j]-'0')+s[j+1]-'0';
            int val=s[j+w]-'0';
            if (table[key]>=0 && table[key]!=val) ok=false;
            table[key]=val;
        }
        if (!ok) continue;
        for (int edge=0;edge<3;++edge) {
            int rule=inferCA(s,w,0,edge,table);
            if (rule>=0) {
                compileCA(s,w,rule,edge,mask);
                return true;
            }
        }
    }
    return false;
}
void maskedCA(const string& s) {
    int n=s.size();
    if (n<300) return;
    vector<pair<double,int>> candidates;
    for (int p=2;p<=min(n/16,160);++p) {
        int len=min(6*p,max(96,2*p)),miss=0;
        for (int i=0;i<len;++i) miss+=s[i]!=s[i+p];
        if (miss<=len*0.29) candidates.emplace_back(double(miss)/len+0.00012*p,p);
    }
    sort(candidates.begin(),candidates.end());
    vector<string> tried;
    for (auto [quality,p]:candidates) {
        (void)quality;
        for (int copies:{7,3,15,1}) {
            string mask(p,'0');
            for (int j=0;j<p;++j) {
                int count=0;
                for (int k=0;k<copies;++k) count+=s[k*p+j]-'0';
                mask[j]+=count>copies/2;
            }
            if (mask.find('1')==string::npos || mask.find('0')==string::npos) continue;
            if (find(tried.begin(),tried.end(),mask)!=tried.end()) continue;
            tried.push_back(mask);
            string u=s;
            for (int i=0,j=0;i<n;++i) {
                u[i]^=mask[j]-'0';
                if (++j==p) j=0;
            }
            if (cellular(u,mask)) return;
            if (tried.size()>=16) return;
        }
    }
}

// A straight-line grammar. Rule IDs are topologically ordered, with 0
// and 1 denoting literal bits. The root can be a sequence of rule IDs.
struct Grammar {
    vector<vector<int>> rhs={{},{}};
    vector<string> small={"0","1"};
    vector<int> root;
    int add(const vector<int>& v) {
        string expanded;
        for (int i:v) {
            if (small[i].empty() || expanded.size()+small[i].size()>180) {
                expanded.clear(); break;
            }
            expanded+=small[i];
        }
        int id=rhs.size();
        rhs.push_back(v); small.push_back(move(expanded));
        return id;
    }
};

struct Branch { int id=-1; vector<int> next; };
// Encode a grammar as a stack machine. All cells left of the pending
// symbols are zero. A branch can push a production and still rejoin its
// caller by returning just to the left of the new stack head.
void grammarProgram(const Grammar& g,int literalLimit,int radix,bool rawDigits,int inlineLimit) {
    int n=g.rhs.size(),stop=n;
    vector<int> refs(n+1),isLiteral(n);
    vector<vector<int>> bodies(n);
    vector<int> root=g.root;
    root.push_back(stop);
    for (int v:root) ++refs[v];
    for (int i=n-1;i>=0;--i) if (refs[i]) {
        isLiteral[i]=!g.small[i].empty() && int(g.small[i].size())<=literalLimit;
        if (!isLiteral[i]) {
            bodies[i]=g.rhs[i];
            for (int child:bodies[i]) ++refs[child];
        }
    }
    // A short, infrequently used production may cost more to dispatch
    // than to repeat. Recount the tokens after inlining for code assignment.
    vector<vector<int>> expanded(n);
    vector<bool> inlined(n);
    for (int i=0;i<n;++i) if (refs[i] && !isLiteral[i]) {
        for (int v:bodies[i]) {
            if (inlined[v])
                expanded[i].insert(expanded[i].end(),expanded[v].begin(),expanded[v].end());
            else expanded[i].push_back(v);
        }
        inlined[i]=refs[i]==1 || (refs[i]<=inlineLimit && expanded[i].size()<=3);
    }
    vector<int> sequence;
    for (int v:root) {
        if (v<n && inlined[v])
            sequence.insert(sequence.end(),expanded[v].begin(),expanded[v].end());
        else sequence.push_back(v);
    }
    using Item=pair<int,int>;
    priority_queue<Item,vector<Item>,greater<Item>> heap;
    vector<Branch> tree;
    fill(refs.begin(),refs.end(),0);
    for (int v:sequence) ++refs[v];
    for (int i=n-1;i>=0;--i) if (refs[i] && !isLiteral[i])
        for (int v:expanded[i]) ++refs[v];
    for (int i=0;i<=n;++i) if (refs[i]) {
        heap.emplace(refs[i],tree.size());tree.push_back({i,{}});
    }
    int first=2+(int(heap.size())-2)%(radix-1);
    while (heap.size()>1) {
        int count=first,total=0;
        first=radix;
        vector<int> children;
        while (count-- && !heap.empty()) {
            auto [w,v]=heap.top();heap.pop();
            children.push_back(v);total+=w;
        }
        reverse(children.begin(),children.end());
        heap.emplace(total,tree.size());tree.push_back({-1,move(children)});
    }
    int top=heap.top().second;
    vector<string> codes(n+1);
    function<void(int,string)> assign=[&](int u,string prefix){
        if (tree[u].id>=0) {codes[tree[u].id]=move(prefix);return;}
        for (int j=0;j<int(tree[u].next.size());++j)
            assign(tree[u].next[j],prefix+(rawDigits ? string(1,'0'+j) : string(j,'0')+"1"));
    };
    assign(top,"");
    auto push=[&](const vector<int>& v) {
        string p;
        for (auto it=v.rbegin();it!=v.rend();++it)
            for (auto k=codes[*it].rbegin();k!=codes[*it].rend();++k) {
                p+='<';if (*k=='1') p+='+';
            }
        return p;
    };
    function<string(int)> dispatcher=[&](int u)->string {
        int id=tree[u].id;
        if (id>=0) {
            if (id==stop) return "<<";
            if (!isLiteral[id]) return push(expanded[id])+"<+<";
            // At the unused cell just before the remainder, the final bit
            // must become the next-iteration flag (always 1).
            return "<"+literal(g.small[id])+(g.small[id].back()=='0' ? "+<" : "<");
        }
        const auto& children=tree[u].next;
        if (rawDigits) {
            return "<+>[+<+>>"+dispatcher(children[1])+"]<[+>>"+dispatcher(children[0])+"<]>";
        }
        string p;
        for (int j=0;j<int(children.size());++j) {
            if (j) p+='>';
            p+="[+>"+dispatcher(children[j])+motion(j+1-int(children.size()))+"]";
        }
        return p;
    };
    offer(push(sequence)+"<+[+>"+dispatcher(top)+">]");
}

void tryGrammar(const Grammar& g) {
    if (g.root.empty() || g.rhs.size()>700 || g.root.size()>30000) return;
    for (int literalLimit:{5,10,20,36,64}) {
        for (int inlineLimit:{1,2,3}) {
            if (g.root.size()>2000 && (literalLimit!=10 || inlineLimit!=2)) continue;
            grammarProgram(g,literalLimit,2,true,inlineLimit);
            for (int radix:{2,3,4,5}) grammarProgram(g,literalLimit,radix,false,inlineLimit);
        }
    }
}

using Task=pair<int,int>; // symbol, remaining substitution depth

// Store a prefix code with one mark and one data cell per bit. After
// consuming a bit both arms of the dispatcher can return to the moving
// stack top, even if the selected production pushed several new symbols.
void bitStackMorph(const vector<vector<int>>& rules,const vector<string>& leaves,
                   const vector<Task>& tasks,const string& prefix,const string& suffix,int radix=2) {
    int m=rules.size();
    if (m<2 || tasks.empty()) return;
    vector<int> counts(m,1);
    for (auto [a,d]:tasks) ++counts[a];
    for (const auto& v:rules) for (int a:v) ++counts[a];
    vector<vector<int>> tree(m);
    using Key=pair<int,int>;
    priority_queue<Key,vector<Key>,greater<Key>> queue;
    for (int a=0;a<m;++a) queue.emplace(counts[a],a);
    int take=2+(m-2)%(radix-1);
    while (queue.size()>1) {
        vector<int> children;
        int weight=0;
        for (int j=0;j<take;++j) {
            auto [w,a]=queue.top();queue.pop();weight+=w;children.push_back(a);
        }
        reverse(children.begin(),children.end());
        queue.emplace(weight,tree.size());tree.push_back(move(children));
        take=radix;
    }
    int root=queue.top().second;
    const string station="[>>]", top="<<[<<]>>";
    auto pop=[](const string& one,const string& zero) {
        return "+<+>>[+<<+>>>"+one+"<]<<[+>>>"+zero+"<<<]>>>";
    };
    const string incr=station+">>[>]+[<]<"+top;
    const string decr=station+">>[>]<+<[<]<"+top;
    for (int header=0;header<=1;++header) {
        vector<string> codes(m+2);
        function<void(int,string)> assign=[&](int a,string bits) {
            if (a<m) {codes[a]=move(bits);return;}
            for (int j=0;j<int(tree[a].size());++j)
                assign(tree[a][j],bits+(radix==2 ? string(1,'0'+j) : string(j,'0')+"1"));
        };
        assign(root,string(1,'0'+header));
        codes[m]=string(1,'1'-header)+"1";codes[m+1]=string(1,'1'-header)+"0";
        auto push=[&](const vector<int>& v) {
            string out;
            for (auto it=v.rbegin();it!=v.rend();++it)
                for (auto b=codes[*it].rbegin();b!=codes[*it].rend();++b)
                    out+=*b=='1'?"<+<+":"<<+";
            return out;
        };
        function<string(int,bool)> select=[&](int a,bool expand)->string {
            if (a>=m) {
                if (radix==2) return pop(select(tree[a][1],expand),select(tree[a][0],expand));
                string out;
                int k=tree[a].size();
                for (int j=0;j<k;++j) {
                    out+=j?"[+]":"+";
                    out+=">[+>"+select(tree[a][j],expand)+motion(2*(j+1-k)-1)+"]>";
                }
                return out;
            }
            if (!expand) return "<"+literal(leaves[a])+(leaves[a].back()=='1'?"+>":">");
            auto v=rules[a];v.push_back(m);
            return push(v);
        };
        // The temporary top bit records the depth test. A positive depth
        // is decremented before its production gets pushed.
        string mode="<<+"+station+">>[+<+<"+top+">+<"+station+">>]<[+>+[>]<+<[<]]<"+top;
        string normal=mode+pop(select(root,true),select(root,false));
        string control=pop(incr,decr);
        vector<int> work;
        int depth=tasks.front().second;
        Tape t;t.p=literal(prefix);
        if (!prefix.empty() && prefix.back()=='1') t.p+='+';
        for (int i=0;i<depth;++i) t.flip(i+2);
        t.go(0);
        for (auto [a,d]:tasks) {
            while (depth<d) {work.push_back(m);++depth;}
            while (depth>d) {work.push_back(m+1);--depth;}
            work.push_back(a);
        }
        // Every pop clears the previous mark before testing its data bit.
        // Nested dispatchers enter directly on the next occupied mark.
        offer(t.p+push(work)+"["+(header?pop(normal,control):pop(control,normal))+"]"+literal(suffix));
    }
}

// A table interpreter shared by every production. The negative half of
// the tape is the pending-bit stack. The positive half is read-only rule
// data, apart from a temporary lane marking the path to the current row.
void tableMorph(const vector<vector<int>>& rules,const vector<string>& leaves,
                const vector<Task>& tasks,const string& prefix,const string& suffix,int lowBits) {
    if (tasks.empty()) return;
    const int m=rules.size();
    vector<int> order(m),rank(m),freq(m);
    for (const auto& row:rules) for (int a:row) ++freq[a];
    for (auto [a,d]:tasks) ++freq[a];
    iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return freq[a]>freq[b];});
    for (int i=0;i<m;++i) rank[order[i]]=i;
    auto token=[&](int i) {
        string p="1";
        for (int j=0;j<lowBits;++j) p+='0'+(i>>j&1);
        return p+string(i>>lowBits,'1')+"0";
    };
    string work;
    int depth=0;
    for (auto [a,d]:tasks) {
        while (depth<d) {work+="01";++depth;}
        while (depth>d) {work+="00";--depth;}
        work+=token(rank[a]);
    }
    vector<int> rom;
    auto row=[&](string bits,const string& literalBits) {
        for (auto i=bits.rbegin();i!=bits.rend();++i) rom.push_back(*i-'0');
        rom.push_back(2);
        for (char c:literalBits) rom.push_back(c-'0');
        rom.push_back(3);
    };
    for (int a:order) {
        string f;
        for (int b:rules[a]) f+=token(rank[b]);
        row(move(f),leaves[a]);
    }
    row(work,"");
    if (rom.size()>8000) return;
    string print=literal(prefix);
    if (!prefix.empty() && prefix.back()=='1') print+='+';

    const string cursor=">>>>[>>>>]",home="<<<<[<<<<]";
    string raw,packed;
    for (int x:rom) raw+=(x==0 ? "0" : x==1 ? "10" : x==2 ? "110" : "111");
    // Initially the source is dense, with one tape cell per encoded bit.
    // Each consumed bit becomes a mark, leaving a searchable gap to the
    // unread prefix. This boot pass spreads the data into its four lanes.
    for (auto i=raw.rbegin();i!=raw.rend();++i) {
        if (*i=='1') packed+='+';
        packed+='>';
    }
    packed+=">>>>>>>>"+rail(rom.size(),4)+"[<<<<]>>>>";
    string rawToRom=">[>]"+cursor,romToRaw=home+"<[<]";
    packed+="[+<<<"+romToRaw;
    packed+="+<[+"+rawToRom+">+<"+romToRaw;
    packed+="+<[+"+rawToRom+">+>+<<"+romToRaw;
    packed+="+<[+"+rawToRom+">>>+<<<"+romToRaw+"]]]";
    packed+=rawToRom+"+>>>>>>>]<<<"+"<<<<[+<<<<]<[<]>[+>]";
    // A direct initialization can be shorter for small tables.
    Tape direct;direct.pos=4*rom.size()+3;
    for (int i=int(rom.size())-1;i>=0;--i) {
        int x=4*(i+1);
        if (rom[i]==3) direct.flip(x+3);
        if (rom[i]>=2) direct.flip(x+2);
        if (rom[i]==1) direct.flip(x+1);
    }
    direct.go(0);
    string p=print+(direct.p.size()<packed.size()?direct.p:packed);
    auto push=[&](const string& v) {
        string a=home;
        for (auto i=v.rbegin();i!=v.rend();++i) {
            a+='+';if (*i=='1') a+=">+<";a+="<<<<";
        }
        return a+cursor;
    };
    const string top=home+">>>>";
    // From the first unvisited ROM cell skip exactly one field or row.
    auto advance=[&](int flag) {
        return motion(flag)+"+[+"+motion(-flag)+"+"+motion(4+flag)+"+]+"+motion(-flag)+"+>>>>";
    };
    const string nextRow=advance(3);
    string seek;
    auto takeStep=[&](const string& step) {
        return top+"+>[+>>>[>>>>]"+cursor+step+home+home+">]>>>[>>>>]";
    };
    for (int j=0;j<lowBits;++j) {
        string moves;for (int k=0;k<(1<<j);++k) moves+=nextRow;
        seek+=takeStep(moves);
    }
    string block;for (int k=0;k<(1<<lowBits);++k) block+=nextRow;
    seek+=top+"+>[+>>>[>>>>]"+cursor+block+home+top+"+>]>>>[>>>>]";
    auto popBit=[&](int v) {
        return top+"+>[+>>>[>>>>]"+motion(v)+"+"+motion(-v)+home+">]>>>[>>>>]";
    };
    auto branch=[&](int v,int tmp,const string& one,const string& zero) {
        Tape t;
        t.flip(tmp);t.go(v);t.p+="[+";t.flip(tmp);t.go(0);t.p+=one;t.go(v);t.p+=']';
        t.go(tmp);t.p+="[+";t.go(0);t.p+=zero;t.go(tmp);t.p+=']';t.go(0);
        return t.p;
    };
    const string inc="<<[<<<<]+[>>>>]<<",dec="<<[<<<<]>>>>+>>>>[>>>>]<<";
    const string reset="<<<<[+<<<<]";
    // Copy one ROM field, bit by bit, onto the pending stack.
    string copy=cursor+">>+[+<<+>[+>>+<<<[<<<<]"+home+">+<"+cursor+cursor+
                "<<<]>>[+<<+>>]<<<[<<<<]"+home+"+[>>>>]"+cursor+">>+]+<<"+reset;
    string emit=cursor+advance(2)+">>+[+<.<+>>>>>>+]+<<"+reset;
    Tape mode;mode.copyXor(-2,-1,-9);mode.go(0);
    string normal=seek+mode.p+branch(-1,-5,dec+push("01")+copy,emit);
    string control=popBit(-1)+branch(-1,-5,inc,dec);
    // Enter the synthetic start rule at depth one.
    p+="<<+>>"+push(token(m))+"<<<<[>>>>"+popBit(-1)+branch(-1,-13,normal,control)+"<<<<]";
    p+=literal(suffix);
    offer(move(p));
}

// Expanding a whole generation in a FIFO also permits compact code: a
// single pass implements the substitution for every generation. The final
// pass emits precisely the requested interval of fully expanded symbols.
void morphQueue(const vector<vector<int>>& rules,const vector<string>& leaf,
                const vector<int>& root,int parents,int skip,int output,
                const string& pre,const string& post) {
    int m=rules.size(),bits=bit_width(unsigned(m-1));
    vector<int> data;
    for (int i=3;int(data.size())<bits;++i) if (i%4) data.push_back(i);
    int w=4*(data.back()/4+1);
    Tape t;
    t.p=literal(pre);
    if (!pre.empty() && pre.back()=='1') t.p+='+';
    t.p+=mirror(rail(parents,w));
    t.pos=1; // the control lane, relative to the first queue slot
    for (int j=0;j<int(root.size());++j) {
        for (int q=0;q<w;q+=4) t.flip(j*w+q);
        for (int b=0;b<bits;++b) if (root[j]>>b&1) t.flip(j*w+data[b]);
    }
    t.go(1);
    auto pass=[&](bool emit) {
        t.p+="[+";
        function<void(int,int)> dec=[&](int b,int id) {
            if (b==bits) {
                if (id>=m) return;
                if (emit) {
                    t.go(2);
                    t.p+=literal(leaf[id]);
                    if (leaf[id].back()=='1') t.p+='+';
                } else {
                    t.go(0);t.p+="[>>>>]";t.pos=0; // relative to old tail
                    const auto& v=rules[id];
                    for (int j=0;j<int(v.size());++j) for (int k=0;k<bits;++k)
                        if (v[j]>>k&1) t.flip(j*w+data[k]);
                    t.go(int(v.size())*w-4);
                    t.p+="+[<<<<+]+[<<<<]";t.pos=-4; // back to just before head
                }
                return;
            }
            // Scratch beyond the already consumed prefix of the queue.
            // It is zero on entry and is released before either child runs.
            int tmp=-w-1-b;
            t.flip(tmp);t.go(data[b]);t.p+="[+";t.flip(tmp);
            dec(b+1,id|(1<<b));t.go(data[b]);t.p+=']';
            t.go(tmp);t.p+="[+";dec(b+1,id);t.go(tmp);t.p+=']';
        };
        dec(0,0);
        for (int q=0;q<w;q+=4) t.flip(q);
        t.go(w+1);t.p+=']';t.pos=1;
    };
    pass(false);
    // Both auxiliary lanes are now empty. Walk over an incomplete first
    // production, build the output marks, and rewind to the first mark.
    t.p+=rail(skip,w,false);
    if (skip) {
        for (int j=-2*w;j<0;++j) {t.go(j);t.p+="[+]";}
        t.go(1);
    }
    t.p+=rail(output,w)+"["+motion(-w)+"]"+motion(w);
    pass(true);
    offer(t.p+literal(post));
}

struct Cover { vector<int> seq; int skip=0; };
void tryCovers(const vector<vector<int>>& rules,const vector<string>& leaf,
               const vector<int>& input,const string& pre,const string& post) {
    int m=rules.size(),n=input.size();
    if (m<2 || m>22 || n<16) return;
    int bits=bit_width(unsigned(m-1)),w=4*((bits+4)/3);
    vector<long long> expanded(m,1),parents(m,0);
    vector<Cover> beam={{input,0}};
    for (int d=1;d<=18 && !beam.empty();++d) {
        vector<Cover> next;
        vector<long long> len(m),internal(m,1);
        for (int a=0;a<m;++a) for (int v:rules[a]) {
            len[a]=min(10000000LL,len[a]+expanded[v]);
            internal[a]=min(10000000LL,internal[a]+parents[v]);
        }
        for (const auto& old:beam) {
            const auto& s=old.seq;
            int size=s.size();
            // Backward word break. At the right edge a prefix is sufficient.
            vector<int> choice(size+1,-1);choice[size]=0;
            for (int i=size-1;i>=0;--i) {
                for (int j=0;j<m;++j) {
                    const auto& a=rules[j];
                    int e=min(size,i+int(a.size()));
                    if (choice[e]>=0 && equal(s.begin()+i,s.begin()+e,a.begin())) {
                        choice[i]=j;break;
                    }
                }
            }
            for (int j=0;j<m && next.size()<45;++j) {
                const auto& a=rules[j];int off=old.skip;
                for (int q=0;q<int(a.size());off+=expanded[a[q++]]) {
                    int count=min(size,int(a.size())-q);
                    if (choice[count]<0 || !equal(s.begin(),s.begin()+count,a.begin()+q)) continue;
                    vector<int> upper={j};
                    int i=count;
                    while (i<size) {
                        int v=choice[i];upper.push_back(v);i+=rules[v].size();
                    }
                    if (upper.size()>=s.size() || off>2000000) continue;
                    bool known=false;
                    for (const auto& item:next) if (item.skip==off && item.seq==upper) {known=true;break;}
                    if (!known) next.push_back({move(upper),off});
                }
            }
        }
        sort(next.begin(),next.end(),[](const Cover& a,const Cover& b){
            return a.seq.size()!=b.seq.size()?a.seq.size()<b.seq.size():a.skip<b.skip;
        });
        if (next.size()>8) next.resize(8);
        for (int i=0;i<min<int>(2,next.size());++i) {
            auto& item=next[i];
            if (item.seq.size()>90) continue;
            long long end=0,visits=0;
            for (int x:item.seq) {end+=len[x];visits+=internal[x];}
            if (end<item.skip+n || (end+visits)*w>9700000) continue;
            // A generation can never contain more live symbols than the
            // total leaves, since every production is nonempty.
            if (10.0*(w/4)*end*visits+3000.0*(end+visits)>2.6e12) continue;
            morphQueue(rules,leaf,item.seq,visits,item.skip,n,pre,post);
        }
        beam=move(next);expanded=move(len);parents=move(internal);
    }
}

// Interpret a stationary substitution with a bounded pending-symbol stack.
// The left edge of the occupied slots is the stack top. Unary depth lives
// immediately beyond the fixed right sentinel. An INC token restores the
// parent's depth after all its children have been visited.
void morphProgram(const vector<vector<int>>& rules,const vector<string>& leaf,
                  const vector<Task>& tasks,const string& prefix,const string& suffix) {
    if (tasks.empty()) return;
    for (int radix:{2,3,4,6}) bitStackMorph(rules,leaf,tasks,prefix,suffix,radix);
    tableMorph(rules,leaf,tasks,prefix,suffix,0);
    tableMorph(rules,leaf,tasks,prefix,suffix,1);
    int m=rules.size(),bits=bit_width(unsigned(m-1)),w=4+bits;
    string step=motion(w),back=motion(-w);
    string station=step+"["+step+"]"; // from a popped slot
    string popped=back+"["+back+"]";  // from sentinel to empty former top
    auto push=[&](const vector<int>& list) {
        Tape t;
        for (auto it=list.rbegin();it!=list.rend();++it) {
            int a=*it,x=t.pos-w;
            t.flip(x+(a==m?1:a==m+1?2:3));
            if (a<m) for (int i=0;i<bits;++i) if (a>>i&1) t.flip(x+4+i);
            t.flip(x);
        }
        return t.p;
    };
    vector<int> work;
    int depth=tasks[0].second;
    for (auto [a,d]:tasks) {
        while (depth<d) {work.push_back(m);++depth;}
        while (depth>d) {work.push_back(m+1);--depth;}
        work.push_back(a);
    }
    Tape t;
    t.p=literal(prefix);
    if (!prefix.empty() && prefix.back()=='1') t.p+='+';
    for (int i=0;i<tasks[0].second;++i) t.flip(i+2);
    t.go(0);t.p+=push(work);
    t.p+="[+";
    // Inc and dec tokens find the depth register and return to the next
    // empty slot, leaving the other alternatives on zero cells.
    t.p+=">[+<"+station+">>[>]+[<]<"+popped+">]";
    t.p+=">[+<<"+station+">>[>]<+<[<]<"+popped+">>]";
    t.p+=">[+<<<"+station;
    // Set the local expansion flag if the depth is positive. Consume one
    // unit of depth in this case. Both paths meet on the sentinel.
    t.p+=">>[+<+<"+popped+">+<"+station+">>]<[+>+[>]<+<[<]]<"+popped;
    t.p+=">>+<"; // local field 1 = expand, field 2 = leaf
    auto select=[&](bool expand) {
        // The symbol bits are consumed at fixed offsets. Branches join in
        // the free slot just below the newly pushed children.
        function<string(int,int)> rec=[&](int level,int id)->string {
            if (level==bits) {
                int start=4+level;
                string p=motion(w-start);
                if (id<m && expand) {
                    vector<int> v=rules[id];v.push_back(m);
                    p+=push(v);
                } else if (id<m) {
                    p+="<"+literal(leaf[id]);
                    if (leaf[id].back()=='1') p+='+';
                    p+='>';
                }
                return p+motion(-w); // free-slot base
            }
            int at=4+level;
            // One scratch per recursion level, in a disjoint empty slot
            // below the old top. Release it before any child pushes.
            int tmp=at-w;
            string a=motion(tmp-at)+"+"+motion(at-tmp);
            a+="[+"+motion(tmp-at)+"+"+motion(at+1-tmp)+rec(level+1,id|(1<<level))+"]";
            a+=motion(tmp-at)+"[+"+motion(at+1-tmp)+rec(level+1,id)+motion(tmp-at)+"]";
            // On either path the local origin now follows the new top.
            return a+motion(at-tmp);
        };
        // rec's abstract return is the free-slot base (zero), independent
        // of the old symbol and the number of children.
        return rec(0,0);
    };
    t.p+="[+>+>>"+select(true)+">]";
    t.p+=">[+>>"+select(false)+">>]";
    t.p+=">]";
    t.p+=motion(w-3)+"]";
    t.p+=literal(suffix); // final test is on the zero sentinel
    offer(move(t.p));
}

struct Level {
    vector<int> seq,pre,post;
    vector<vector<int>> def;
};
// Recover a grouping phase using the number of distinct complete blocks.
// A second pass builds the exact dictionary and retains both partial edges.
Level groupLevel(const vector<int>& in,int k) {
    Level bestLevel;
    int bestTypes=100000,off=0;
    for (int j=0;j<k;++j) {
        map<vector<int>,int> types;
        for (int i=j;i+k<=min<int>(in.size(),3500);i+=k) {
            types.emplace(vector<int>(in.begin()+i,in.begin()+i+k),0);
            if (int(types.size())>=bestTypes) break;
        }
        if (int(types.size())<bestTypes) {bestTypes=types.size();off=j;}
    }
    if (bestTypes>48) return bestLevel;
    map<vector<int>,int> dict;
    int i=off;
    for (;i+k<=int(in.size());i+=k) {
        vector<int> v(in.begin()+i,in.begin()+i+k);
        auto [it,fresh]=dict.emplace(v,dict.size());
        if (fresh) bestLevel.def.push_back(v);
        bestLevel.seq.push_back(it->second);
        if (dict.size()>50) return {};
    }
    bestLevel.pre.assign(in.begin(),in.begin()+off);
    bestLevel.post.assign(in.begin()+i,in.end());
    return bestLevel;
}

// Isomorphism of adjacent substitution tables. Mapping the children of
// each upper rule must recover an entire lower rule, with consistent names.
vector<int> alphabetMap(const Level& lower,const Level& upper,int m) {
    if (int(lower.def.size())!=m || int(upper.def.size())>m || upper.def.size()<2) return {};
    vector<int> ids(m,-1),inverse(m,-1),order(upper.def.size());
    iota(order.begin(),order.end(),0);
    int budget=20000;
    function<bool(int)> visit=[&](int depth) {
        if (--budget<0) return false;
        if (depth==int(order.size()))
            return find(ids.begin(),ids.end(),-1)==ids.end();
        int bestIndex=depth,most=-1;
        for (int i=depth;i<int(order.size());++i) {
            int known=0;
            for (int x:upper.def[order[i]]) known+=ids[x]>=0;
            if (known>most) {most=known;bestIndex=i;}
        }
        swap(order[depth],order[bestIndex]);
        const auto& a=upper.def[order[depth]];
        for (const auto& b:lower.def) {
            if (a.size()!=b.size()) continue;
            bool ok=true;vector<int> set;
            for (size_t j=0;j<a.size();++j) {
                int x=a[j],y=b[j];
                if (ids[x]==y) continue;
                if (ids[x]>=0 || inverse[y]>=0) {ok=false;break;}
                ids[x]=y;inverse[y]=x;set.push_back(x);
            }
            if (ok && visit(depth+1)) return true;
            for (int x:set) {inverse[ids[x]]=-1;ids[x]=-1;}
        }
        swap(order[depth],order[bestIndex]);return false;
    };
    if (!visit(0)) return {};
    return ids;
}

void uniformWords(const string& s) {
    vector<int> input;
    for (char c:s) input.push_back(c-'0');
    for (int k=2;k<=9;++k) {
        vector<Level> levels;
        for (int i=0;i<14;++i) {
            const auto& seq=i ? levels.back().seq : input;
            if (seq.size()<size_t(2*k)) break;
            auto l=groupLevel(seq,k);
            if (l.seq.empty()) break;
            levels.push_back(move(l));
        }
        vector<string> words={"0","1"};
        string pre,post;
        for (int base=0;base+2<int(levels.size());++base) {
            Level& l=levels[base];
            auto spell=[&](const vector<int>& v) {
                string w;for (int i:v) w+=words[i]; return w;
            };
            pre+=spell(l.pre);post=spell(l.post)+post;
            vector<string> current;
            for (const auto& v:l.def) current.push_back(spell(v));
            words=move(current);
            int m=words.size();
            if (words[0].size()>180) break;
            if (m<2 || m>18) continue;
            auto perm=alphabetMap(levels[base+1],levels[base+2],m);
            if (perm.empty()) continue;
            vector<vector<int>> rules(m);
            map<vector<int>,int> inv;
            for (int i=0;i<m;++i) {
                rules[perm[i]]=levels[base+1].def[i];
                inv[rules[perm[i]]]=perm[i];
            }
            tryCovers(rules,words,l.seq,pre,post);
            // Compress the actual symbol stream with the verified table;
            // grouping is legal only if every complete word is present.
            vector<int> seq=l.seq;
            vector<Task> front,backTasks;
            for (int d=0;d<18;++d) {
                if (seq.size()<=50) {
                    auto jobs=front;
                    for (int x:seq) jobs.emplace_back(x,d);
                    jobs.insert(jobs.end(),backTasks.begin(),backTasks.end());
                    morphProgram(rules,words,jobs,pre,post);
                }
                if (seq.size()<size_t(2*k)) break;
                bool found=false;
                for (int off=0;off<k && !found;++off) {
                    vector<int> upper;
                    int i=off;
                    for (;i+k<=int(seq.size());i+=k) {
                        auto it=inv.find(vector<int>(seq.begin()+i,seq.begin()+i+k));
                        if (it==inv.end()) break;
                        upper.push_back(it->second);
                    }
                    if (i+k<=int(seq.size())) continue;
                    for (int j=0;j<off;++j) front.emplace_back(seq[j],d);
                    vector<Task> suffix;
                    for (;i<int(seq.size());++i) suffix.emplace_back(seq[i],d);
                    backTasks.insert(backTasks.begin(),suffix.begin(),suffix.end());
                    seq=move(upper);found=true;
                }
                if (!found) break;
            }
        }
    }
}

// Return words are the pieces between consecutive occurrences of a marker.
// For a substitutive sequence, two choices of marker can yield the same
// sequence of piece IDs, up to renaming and a shift. This recovers variable-
// length productions without assuming that the target begins at a boundary.
struct Returns {string seq,pre,post;vector<string> words;};
Returns returnWords(const string& s,const string& mark,int cap) {
    Returns r;
    size_t begin=s.find(mark);
    if (begin==string::npos) return r;
    r.pre=s.substr(0,begin);
    unordered_map<string,int> ids;
    for (;;) {
        size_t next=s.find(mark,begin+1);
        if (next==string::npos) break;
        if (next-begin>200) return {};
        string w=s.substr(begin,next-begin);
        auto [it,fresh]=ids.emplace(w,ids.size());
        if (fresh) r.words.push_back(w);
        if (int(ids.size())>cap) return {};
        r.seq+=char(it->second);
        begin=next;
    }
    r.post=s.substr(begin);
    return r;
}
uint64_t equalityPattern(const string& s,int p) {
    array<int,32> labels{};
    int next=1;uint64_t h=1;
    for (int j=0;j<28;++j) {
        int& a=labels[static_cast<unsigned char>(s[p+j])];
        if (!a) a=next++;
        h=h*257+a;
    }
    return h;
}
void substitutionSearch(const string& s) {
    if (s.size()<1800) return;
    string sample=s.substr(0,40000);
    struct Model {int size;string marker,upper;vector<vector<int>> rules;};
    vector<Model> models;
    vector<string> markers;
    for (int k:{1,2,3,4,5,6,8,11,16,24}) {
        map<string,int> count;
        for (int i=0;i+k<min<int>(1800,sample.size());++i) ++count[s.substr(i,k)];
        vector<pair<int,string>> v;
        for (auto& [key,c]:count) v.emplace_back(-c,key);
        sort(v.begin(),v.end());
        for (int i=0;i<min<int>(14,v.size());++i) markers.push_back(v[i].second);
    }
    unordered_map<string,bool> seen;
    for (const auto& w:markers) {
        auto a=returnWords(sample,w,22);
        int m=a.words.size();
        if (m<2 || a.seq.size()<150 || !seen.emplace(a.seq.substr(0,400),true).second) continue;
        unordered_map<uint64_t,vector<int>> table;
        for (int i=0;i+28<=min<int>(4000,a.seq.size());++i) {
            auto& list=table[equalityPattern(a.seq,i)];
            if (list.size()<30) list.push_back(i);
        }
        vector<string> upperMarkers;
        for (int j=0;j<m;++j) upperMarkers.push_back(string(1,char(j)));
        for (int j=0;j<40 && j+2<int(a.seq.size());++j) {
            string u=a.seq.substr(j,2);
            if (find(upperMarkers.begin(),upperMarkers.end(),u)==upperMarkers.end()) upperMarkers.push_back(u);
        }
        for (const string& u:upperMarkers) {
            auto b=returnWords(a.seq,u,m);
            if (int(b.words.size())!=m || b.seq.size()<65) continue;
            vector<int> perm;
            for (int p:{0,int(b.seq.size()/5),int(b.seq.size()/2)}) {
                if (p+28>int(b.seq.size())) continue;
                auto it=table.find(equalityPattern(b.seq,p));
                if (it==table.end()) continue;
                for (int j:it->second) {
                    vector<int> from(m,-1),to(m,-1);int len=0;
                    for (;p+len<int(b.seq.size()) && j+len<int(a.seq.size());++len) {
                        int x=b.seq[p+len],y=a.seq[j+len];
                        if (from[x]==y) continue;
                        if (from[x]>=0 || to[y]>=0) break;
                        from[x]=y;to[y]=x;
                    }
                    if (len>=60 && find(from.begin(),from.end(),-1)==from.end()) {perm=move(from);break;}
                }
                if (!perm.empty()) break;
            }
            if (perm.empty()) continue;
            vector<vector<int>> rules(m);
            int cost=12*m;
            for (int j=0;j<m;++j) {
                rules[perm[j]].assign(b.words[j].begin(),b.words[j].end());
                cost+=7*b.words[j].size()+a.words[j].size();
            }
            if (none_of(models.begin(),models.end(),[&](const Model& x){return x.marker==w && x.rules==rules;}))
                models.push_back({cost,w,u,move(rules)});
        }
    }
    sort(models.begin(),models.end(),[](const auto& a,const auto& b){return a.size<b.size;});
    for (int i=0;i<min<int>(5,models.size());++i) {
        const auto& model=models[i];
        auto a=returnWords(s,model.marker,model.rules.size());
        if (a.words.size()!=model.rules.size()) continue;
        vector<int> symbols(a.seq.begin(),a.seq.end());
        tryCovers(model.rules,a.words,symbols,a.pre,a.post);
        map<string,int> names;
        for (int j=0;j<int(model.rules.size());++j)
            names[string(model.rules[j].begin(),model.rules[j].end())]=j;
        vector<Task> front,suffix;
        string seq=a.seq;
        for (int d=0;d<18;++d) {
            if (seq.size()<=70) {
                auto jobs=front;
                for (unsigned char j:seq) jobs.emplace_back(j,d);
                jobs.insert(jobs.end(),suffix.begin(),suffix.end());
                morphProgram(model.rules,a.words,jobs,a.pre,a.post);
            }
            size_t left=seq.find(model.upper);
            if (left==string::npos) break;
            size_t pos=left;string upper;
            bool valid=true;
            for (;;) {
                size_t next=seq.find(model.upper,pos+1);
                if (next==string::npos) break;
                auto it=names.find(seq.substr(pos,next-pos));
                if (it==names.end()) {valid=false;break;}
                upper+=char(it->second);pos=next;
            }
            if (!valid || upper.empty() || upper.size()>=seq.size()) break;
            for (size_t j=0;j<left;++j) front.emplace_back(seq[j],d);
            vector<Task> tail;
            for (size_t j=pos;j<seq.size();++j) tail.emplace_back(seq[j],d);
            suffix.insert(suffix.begin(),tail.begin(),tail.end());
            seq=move(upper);
        }
    }
}
void pairGrammar(const string& s,bool backwards=false) {
    Grammar g;
    vector<int> seq;
    for (char c:s) seq.push_back(c-'0');
    if (backwards) reverse(seq.begin(),seq.end());
    for (int step=0;step<450 && seq.size()>4;++step) {
        unordered_map<uint32_t,int> freq;
        int common=0;uint32_t choice=0;
        for (size_t i=1;i<seq.size();++i) {
            uint32_t k=(uint32_t(seq[i-1])<<16)|seq[i];
            int f=++freq[k];
            if (f>common) {common=f;choice=k;}
        }
        if (common<3) break;
        int left=choice>>16,right=choice&65535,id=g.add({left,right});
        size_t j=0;
        for (size_t i=0;i<seq.size();++i) {
            if (i+1<seq.size() && seq[i]==left && seq[i+1]==right) {seq[j++]=id;++i;}
            else seq[j++]=seq[i];
        }
        seq.resize(j);
    }
    if (backwards) {
        reverse(seq.begin(),seq.end());
        for (auto& v:g.rhs) reverse(v.begin(),v.end());
        for (auto& w:g.small) reverse(w.begin(),w.end());
    }
    g.root=move(seq);tryGrammar(g);
}
bool lowComplexity(const string& s) {
    if (s.size()<100) return false;
    array<unsigned char,65536> seen{};
    int v=0,n=0;
    for (int i=0;i<min<int>(6000,s.size());++i) {
        v=((v<<1)|(s[i]-'0'))&65535;
        if (i>=15 && !seen[v]) {seen[v]=1;++n;}
    }
    return n<1350;
}

// A queue transducer consumes g bits of its own output and appends a run
// whose length is selected by those bits. The mark lane spans precisely
// the unread portion, so both the tail and the front can be found by scans.
void queueCode(const string& s,const vector<int>& starts,int skip,int read,
               int g,const vector<int>& lengths,long long workBound) {
    if (workBound>2400000000000LL) return;
    int pairs=(int(starts.size())-1-skip-1)/2;
    if (pairs<1) return;
    Tape init; init.p=mirror(rail(pairs,8*g));
    // Just before the read head, no live queue mark has been set.
    init.go(-1);init.p+=literal(s.substr(0,starts[skip]));
    if (s[starts[skip]-1]=='1') init.p+='+';
    for (int i=read;i<starts[skip];++i) {
        int x=4*(i-read);
        if (s[i]=='1') init.flip(x+1);
        init.flip(x+2);
    }
    init.go(0);
    string program=init.p+"[";
    for (int half=0;half<2;++half) {
        int bit=(s[starts[skip]]-'0')^half;
        Tape t;
        for (int j=0;j<g;++j) t.flip(4*j+2);
        function<void(int,int)> select=[&](int j,int key) {
            if (j==g) {
                int cnt=max(1,lengths[key]);
                t.go(4*g+2); t.p+="[>>>>]";
                for (int i=0;i<cnt;++i) {
                    if (bit) t.p+="<+>";
                    if (i==0) t.p+="<"+string(cnt,'.')+">";
                    t.p+="+>>>>";
                }
                t.p+="<<<<[<<<<]";t.pos=4*(g-1)+2;
                return;
            }
            int data=4*j+1,tmp=4*j+3;
            t.flip(tmp);t.go(data);t.p+="[+";t.flip(tmp);
            select(j+1,key*2+1);t.go(data);t.p+=']';
            t.go(tmp);t.p+="[+";
            select(j+1,key*2);t.go(tmp);t.p+=']';
        };
        select(0,0);t.go(4*g);
        program+=t.p;
    }
    program+="]";
    program+=literal(s.substr(starts[skip+pairs*2]));
    offer(move(program));

    int groups=int(starts.size())-2-skip;
    long long transfer=0;
    for (int j=0;j<groups;++j) {
        int q=read+j*g,ones=count(s.begin()+q,s.begin()+q+g,'1');
        transfer+=10LL*(starts[skip+j]-q+40)*(ones+1)+900;
    }
    if (transfer>2650000000000LL) return;
    Tape a;
    a.p=mirror(rail(groups,4*g));
    a.go(-1);a.p+=literal(s.substr(0,starts[skip]));
    if (s[starts[skip]-1]=='1') a.p+='+';
    for (int i=read;i<starts[skip];++i) {
        int x=4*(i-read);
        if (s[i]=='1') a.flip(x+1);
        a.flip(x+2);
    }
    if (s[starts[skip]]=='1') a.flip(4*(starts[skip]-read)+1);
    a.go(0);a.p+='[';
    // Bring the key to the tail. Every source cell is read exactly once.
    for (int j=0;j<g;++j) {
        int bit=4*j+1;
        a.go(bit);a.p+="[+>[>>>>]";a.pos=2;
        a.flip(4*(j+1)+1);a.go(2);a.p+="<<<<[<<<<]";a.pos=-2;
        a.go(bit);a.p+=']';
    }
    for (int j=0;j<g;++j) a.flip(4*j+2);
    a.go(4*g+2);a.p+="[>>>>]";a.pos=2;
    // Factor out the common part of each run before discriminating the
    // next key bit. All leaves leave a unary length on the scratch lane.
    function<void(int,int,int)> decode=[&](int j,int key,int marked) {
        int span=1<<(g-j);
        int lo=32;
        for (int k=key*span;k<(key+1)*span;++k) lo=min(lo,max(1,lengths[k]));
        for (int k=marked;k<lo;++k) a.flip(4*k+3);
        if (j==g) return;
        int data=4*(j+1)+1,tmp=data+1;
        a.flip(tmp);a.go(data);a.p+="[+";a.flip(tmp);
        decode(j+1,key*2+1,lo);a.go(data);a.p+=']';
        a.go(tmp);a.p+="[+";decode(j+1,key*2,lo);a.go(tmp);a.p+=']';
    };
    decode(0,0,0);
    a.go(3);
    // The next run's polarity travels at the queue tail. Copy it along
    // the marked run, then flip the first cell just beyond the new tail.
    a.p+="[+<+<.[+>>+>>+<<<<]>>[+<<+>>]>>>>]<<+><<<<[<<<<]>>]";
    a.p+=literal(s.substr(starts[skip+groups]));
    offer(move(a.p));
}
void selfQueue(const string& s) {
    int n=s.size();
    if (n<600) return;
    vector<int> starts={0};
    for (int i=1;i<n;++i) if (s[i]!=s[i-1]) starts.push_back(i);
    starts.push_back(n);
    int runs=int(starts.size())-1;
    if (runs<100 || runs>n*0.85 || runs<n/22) return;
    int maxRun=0;
    for (int j=12;j<min(400,runs-1);++j) maxRun=max(maxRun,starts[j+1]-starts[j]);
    if (maxRun>18) return;
    for (int g=1;g<=5;++g) {
        vector<int> keys(n-g+1);
        for (int i=0,k=0;i<n;++i) {
            k=(k*2+s[i]-'0')&((1<<g)-1);
            if (i+1>=g) keys[i+1-g]=k;
        }
        for (int skip=1;skip<min(runs-80,180);++skip) {
            for (int read=0;read+g<=min(150,starts[skip]);++read) {
                array<int,32> lut{};
                long long cost=0;
                bool valid=true;
                for (int j=skip,q=read;j<runs;++j,q+=g) {
                    if (q+g>starts[j]) {valid=false;break;}
                    int length=starts[j+1]-starts[j],k=keys[q];
                    if (length>32 || (lut[k] && lut[k]!=length &&
                        (j+1<runs || length>lut[k]))) {valid=false;break;}
                    if (!lut[k]) lut[k]=length;
                    cost+=10LL*(starts[j]-q)+600;
                }
                if (valid) {
                    queueCode(s,starts,skip,read,g,vector<int>(lut.begin(),lut.begin()+(1<<g)),cost);
                    return;
                }
            }
        }
    }
}
// The middle program starts on blank tape. At its exit the head may be
// anywhere, so clear its cell before emitting the literal suffix.
template<class Compile>
void cropped(const string& s,int left,int right,Compile compile) {
    string middle=s.substr(left,s.size()-left-right);
    string saved=move(best);
    best=literal(middle);
    compile(middle);
    string inner=move(best);best=move(saved);
    if (inner.size()>=best.size()) return;
    string p=literal(s.substr(0,left));
    if (left && s[left-1]=='1') p+='+';
    p+=inner;
    if (right) p+="[+]"+literal(s.substr(s.size()-right));
    offer(move(p));
}

// An input can begin partway through a row. Away from the two row ends
// the elementary update still holds, regardless of that unknown offset.
void shiftedCA(const string& s) {
    int n=s.size();
    for (int w=5;w<=min(2048,n/10);++w) {
        int votes[8][2]={},ones=0;
        for (unsigned t=0;t<160;++t) {
            int j=1+(uint32_t((t+19)*2654435761u)%unsigned(n-w-2));
            int key=4*(s[j-1]-'0')+2*(s[j]-'0')+s[j+1]-'0';
            ++votes[key][s[j+w]-'0'];ones+=s[j+w]-'0';
        }
        if (ones<5 || ones>155) continue;
        int loss=0;array<int,8> rule;
        for (int k=0;k<8;++k) {
            loss+=min(votes[k][0],votes[k][1]);
            rule[k]=votes[k][0]==votes[k][1]?-1:int(votes[k][1]>votes[k][0]);
        }
        if (loss>6) continue;
        int phase=-1;
        for (int j=1;j<min(n-w,25000);++j) {
            int k=4*(s[j-1]-'0')+2*(s[j]-'0')+s[j+1]-'0';
            if (rule[k]>=0 && s[j+w]-'0'!=rule[k]) {phase=j%w;break;}
        }
        if (phase<0) continue;
        array<int,8> unknown;unknown.fill(-1);
        for (int off:{phase,(phase+1)%w,w}) if (off)
            for (int edge=0;edge<3;++edge) {
                int r=inferCA(s,w,off,edge,unknown);
                if (r<0) continue;
                cropped(s,off,0,[&](const string& u){compileCA(u,w,r,edge,{});});
                return;
            }
    }
}

void compactModels(const string& s) {
    linearFeedback(s);
    if (!cellular(s) && best.size()>1500) maskedCA(s);
    fractions(s,false);
    fractions(s,true);
    if (best.size()>2200) clocked(s);
    if (best.size()>2200) selfQueue(s);
}
void synthesize(const string& s) {
    best=literal(s);
    periodic(s);
    longRuns(s);
    if (best.size()>65) {
        if (patchedPeriod(s)) {
            linearFeedback(s);
            fractions(s,false);
            fractions(s,true);
            return;
        }
        int ones=count(s.begin(),s.end(),'1');
        if (best.size()<1300 && min<int>(ones,s.size()-ones)<=20) return;
        compactModels(s);
        if (best.size()>1800 && lowComplexity(s)) {
            uniformWords(s);
            pairGrammar(s);
            if (best.size()>1300 && best.size()<15000) pairGrammar(s,true);
            if (best.size()>1200) substitutionSearch(s);
        }
        if (s.size()>=8000 && best.size()>s.size()/9) {
            shiftedCA(s);
            for (auto [l,r]:{pair{0,16},pair{16,0},pair{128,128}}) {
                if (best.size()<=s.size()/9) break;
                cropped(s,l,r,[&](const string& u){periodic(u);compactModels(u);});
            }
        }
    }
}
} // namespace

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    string s;
    if (!(cin>>n>>s) || s.empty()) return 0;
    synthesize(s);
    cout<<best<<'\n';
    return 0;
}
