from pathlib import Path
folder=Path('agents/submissions')
src=(folder/'sk_round2_shared.cpp').read_text(encoding='utf8')
def rep(a,b):
    global src
    assert src.count(a)==1,a
    src=src.replace(a,b)
rep('    Clock::time_point lastGain;', '    uint64_t lastGainWork=0;\n    bool beganAnchors=false;')
rep('        lastGain=start;','')
rep('            lastGain=Clock::now();','            lastGainWork=effort()+160*trials;')
rep('        n=maxLeaves; end=stop;\n        for (auto* r:', '        beganAnchors=true;\n        n=maxLeaves; end=stop;\n        for (auto* r:')
rep('            end=begin+(end-begin)*60/100;', '            end=begin+(end-begin)*80/100;')
a=src.index('            if (!broadRules && full>8')
b=src.index('            uint64_t used = effort()-initialWork;',a)
src=src[:a]+'''            if (full>8 && n==full && (batch&7)==0) {
                // Candidate count covers the work on cheap or already known
                // terms. Fixed work checkpoints keep a clock tick from picking
                // a different population halfway through a generation.
                uint64_t budgetMs=chrono::duration_cast<chrono::milliseconds>(finish-begin).count();
                uint64_t work=effort()+160*trials;
                uint64_t target=budgetMs*(broadRules ? 24000 : expensiveRecord ? 37500 : 33500);
                uint64_t sinceGain=work-lastGainWork;
                if (work>=target && (broadRules || sinceGain>budgetMs*3600 ||
                                      work>target+budgetMs*4200)) break;
                if (!broadRules && Clock::now()>begin+(finish-begin)*92/100) break;
            }
'''+src[b:]
rep('    search.run();\n    auto finish=', '''    search.run();
    if (n>8 && !search.beganAnchors && Clock::now()<end) search.anchorSearch(end);
    auto finish=''')
(folder/'sk_round2_steady.cpp').write_text(src,encoding='utf8')

