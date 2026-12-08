#define main competition_main
#include "../../submissions/compression_singularity.cpp"
#undef main

int main() {
    int mode,m;
    cin>>mode>>m;
    vector<vector<int>> rules(m);
    vector<string> leaves(m);
    for (int a=0,n;a<m;++a) {
        cin>>leaves[a]>>n;
        rules[a].resize(n);
        for (auto &v:rules[a]) cin>>v;
    }
    best=string(2000000,'>');
    if (mode!=3) {
        int n;cin>>n;vector<Task> tasks(n);
        for (auto& [a,d]:tasks) cin>>a>>d;
        if (mode<2) tableMorph(rules,leaves,tasks,"101","010",mode);
        else if (mode>=4) bitStackMorph(rules,leaves,tasks,"101","010",mode-2);
        else morphProgram(rules,leaves,tasks,"101","010");
    } else {
        int n,p,skip,length;cin>>n>>p>>skip>>length;
        vector<int> root(n);for (int& a:root) cin>>a;
        morphQueue(rules,leaves,root,p,skip,length,"101","010");
    }
    cout<<best<<'\n';
}
