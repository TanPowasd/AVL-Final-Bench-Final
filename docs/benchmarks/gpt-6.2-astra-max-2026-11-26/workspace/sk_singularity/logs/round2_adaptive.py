from pathlib import Path
import sys
folder=Path('agents/submissions')
src=(folder/'sk_round2_wide.cpp').read_text(encoding='utf8')
def rep(a,b):
    global src
    assert src.count(a)==1,a
    src=src.replace(a,b)
rep('    int n, maxLeaves, vmax, req, likely, best, bestSize = 100;','''    int n, maxLeaves, vmax, req, likely, best, bestSize = 100;
    bool broadRules, expensiveRecord=false;
    Clock::time_point lastGain;
    vector<pair<int,int>> deferred;''')
rep('        light.slow.resize(1<<17);','''        int high=max(rule.ops[0].size(),rule.ops[1].size());
        int low=min(rule.ops[0].size(),rule.ops[1].size());
        int freeLeaves=n-(req<0 ? 0 : s.tree[req].size-1);
        // A branching rewrite allocates more applications per head reduction.
        // Give the first simulation more space on these rules and on long trees.
        broadRules=high>=4 || (2*high+low)*freeLeaves>128;
        lastGain=start;
        if (broadRules) light.slow.resize(1<<17);''')
rep('        e.start(min(vmax, budgets[stage]), stage);','''        static constexpr int smaller[] = {1100,4900,22000,110000,1000000};
        e.start(min(vmax,broadRules ? budgets[stage] : smaller[stage]),stage);''')
rep('            recordTier = stage;', '''            recordTier = stage;
            expensiveRecord |= stage>=2;
            lastGain=Clock::now();''')
rep('''        n = maxLeaves;
        evaluate(id, level + 1);
        n = activeSize;''','''        if (!broadRules && s.tree[id].size>n) deferred.push_back({id,level+1});
        else {
            n=maxLeaves;
            evaluate(id,level+1);
            n=activeSize;
        }''')
rep('            for (auto& bank : small) for (int& id : bank) use(id);','''            for (auto& bank : small) for (int& id : bank) use(id);
            for (auto& row:deferred) use(row.first);''')
rep('        seedAnchors();\n        for (int size=4;', '''        if (int(s.tree.size())>Syntax::maxTrees-60000) compact();
        for (auto [id,stage]:deferred) {
            evaluate(id,stage);
            if (!live()) return;
        }
        deferred.clear();
        seedAnchors();
        for (int size=4;''')
rep('        int full = n;', '''        int full = n;
        auto finish=end;
        if (broadRules && n>8) {
            end=begin+(end-begin)*60/100;
            for (auto* r:{&light,&heavy,&eager,&symbolic}) r->end=end;
        }''')
rep('            uint64_t used = effort()-initialWork;','''            if (!broadRules && full>8 && n==full && (batch&7)==0) {
                auto now=Clock::now();
                double part=chrono::duration<double>(now-begin).count()/
                            chrono::duration<double>(finish-begin).count();
                double silence=chrono::duration<double>(now-lastGain).count()/
                               chrono::duration<double>(finish-begin).count();
                if (part>(expensiveRecord ? .87 : .69) && (silence>.11 || part>.91)) break;
            }
            uint64_t used = effort()-initialWork;''')
rep('''        }
    }
};

static string clean''','''        }
        if (full>8) anchorSearch(finish);
    }
};

static string clean''')
rep('''    Search search(n, vmax, syntax, rule, start, n<=8 ? end : start+(end-start)*60/100);
    search.run();
    if (n>8) search.anchorSearch(end);''','''    Search search(n,vmax,syntax,rule,start,end);
    search.run();''')
(folder/'sk_round2_adaptive.cpp').write_text(src,encoding='utf8')

