from pathlib import Path
folder=Path('agents/submissions')
p=(folder/'sk_round2_frontier.cpp').read_text(encoding='utf8')
def rep(a,b):
    global p
    assert p.count(a)==1,a
    p=p.replace(a,b)
rep('            if (full>8 && n==full && (batch&7)==0) {','''            // Finite computations in these strict-tail systems can emerge
            // several promotion tiers late. Keep their full search window.
            if (!bothTails && full>8 && n==full && (batch&7)==0) {''')
rep('        if (full>8) anchorSearch(finish);','        if (full>8 && !bothTails) anchorSearch(finish);')
rep('    if (n>8 && !search.beganAnchors && Clock::now()<end) search.anchorSearch(end);','    if (n>8 && !search.bothTails && !search.beganAnchors && Clock::now()<end) search.anchorSearch(end);')
rep('    auto end = start + chrono::milliseconds(max(1, int(tl * .925) - 8));','    auto end = start + chrono::milliseconds(max(1, int(tl * (rule.usesBothTails() ? .945 : .925)) - 8));')
(folder/'sk_round2_patience.cpp').write_text(p,encoding='utf8')

