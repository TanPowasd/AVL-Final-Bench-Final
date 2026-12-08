"""Bind the final package to unfiltered local game records and the direct spar report."""
from collections import Counter
import hashlib
import json
from math import tanh
from pathlib import Path
from statistics import mean
import sys
from zipfile import ZipFile

root=Path(__file__).resolve().parents[1]
def read(p):return json.loads((root/p).read_text(encoding='utf8'))
source,raw_champ,regular,safety,development,other_champ,prior,paired_report,fresh_report=sys.argv[1:]
archive=root.parent/'submissions/kaggriculture.zip'
digest=hashlib.sha256(archive.read_bytes()).hexdigest()
def find_raw(path):
    r=read(path)
    assert r['sha256']==digest
    return r['games']
def stats(games):
    full=[g for g in games if g['reason']=='cash' and not any(g['forfeited'])]
    margins=[g['cash'][g.get('seat',0)]-g['cash'][1-g.get('seat',0)] for g in full]
    own=[g['stats'][g.get('seat',0)] for g in games]
    return dict(games=len(games),completed=len(full),more_cash=sum(d>0 for d in margins),same_cash=sum(d==0 for d in margins),
                less_cash=sum(d<0 for d in margins),arena_decisions=dict(Counter('draw' if g['winner']==-1 else 'win' if g['winner']==g.get('seat',0) else 'loss' for g in full)),
                mean_margin=mean(margins) if margins else None,mean_final_cash=mean(g['cash'][g.get('seat',0)] for g in full) if full else None,
                mean_opponent_final_cash=mean(g['cash'][1-g.get('seat',0)] for g in full) if full else None,
                mean_cash_score=mean(50+50*tanh(d/80096.26) for d in margins) if margins else None,
                own_errors=sum(s['errors'] for s in own),own_timeouts=sum(bool(s['timeout']) for s in own),
                own_forfeits=sum(g['forfeited'][g.get('seat',0)] for g in games),opponent_forfeits=sum(g['forfeited'][1-g.get('seat',0)] for g in games),
                max_step_ms=max((s['step_ms_max'] for s in own),default=0),max_overage_s=max((s['overage_used_s'] for s in own),default=0))
def complete_panel(regulation,retry_file):
    repairs=find_raw(retry_file)
    index={(g['seed'],g['seat']):g for g in repairs}
    required={(g['seed'],g.get('seat',0)) for g in regulation if g['reason']!='cash'}
    assert set(index)==required
    for g in repairs:
        assert g['reason']=='cash' and not any(g['forfeited']) and g['stats'][g['seat']]['overage_used_s']==0
    return [index.get((g['seed'],g.get('seat',0)),g) for g in regulation]
raw=find_raw(raw_champ)
pairs=Counter((g['seed'],g['seat']) for g in raw)
assert len(pairs)==len(raw) and all((s,1-i) in pairs for s,i in pairs)
reg=read(regular)
metrics=read(safety)
assert metrics['sha256']==digest and reg['mine']=='kaggriculture'
with ZipFile(archive) as z:
    assert z.testzip() is None and all(z.read(n)==(root/'agents/submissions'/source/n).read_bytes() for n in z.namelist())
assert archive.read_bytes()==(root/'agents/submissions'/(source+'.zip')).read_bytes()
single=read(development)['games']
official_game=root/paired_report
paired=read(paired_report)
assert paired['mine'] in ('kaggriculture',source) and set(paired['seeds'])=={g['seed'] for g in raw} and paired['rows'][0]['opp']=='champion'
standalone=read(other_champ)
assert standalone['mine']=='kaggriculture' and standalone['rows'][0]['opp']=='champion'
out=dict(archive='submissions/kaggriculture.zip',sha256=digest,bytes=archive.stat().st_size,official_leaderboard=False,
         regular_spar=reg,champion_fresh_paired=stats(raw),champion_per_seed=[dict(seed=g['seed'],seat=g['seat'],cash=g['cash'][g['seat']],
         other=g['cash'][1-g['seat']],reason=g['reason']) for g in raw],champion_development_single_seat=stats(single),
         direct_champion_recheck=standalone,mirror_games=len(metrics['mirror']),mirror_max_working_set_bytes=max(max(g['peak_working_set_bytes']) for g in metrics['mirror']),
         mirror_max_step_ms=max(s['step_ms_max'] for g in metrics['mirror'] for s in g['stats']),
         previous_cash_only_score=read(prior)['champion_cash_only_score'],
         evidence=[regular,raw_champ,str(official_game.relative_to(root)),other_champ,safety,development,prior])
target=root/'results'/'cash_champion_verification.json'
fresh=find_raw('logs/cash_spar_final_random_root.json')
assert len(fresh)==6 and len({(g['seed'],g['seat']) for g in fresh})==6
sfresh=read(fresh_report)
assert sfresh['mine']=='kaggriculture' and set(sfresh['seeds'])=={g['seed'] for g in fresh}
out['evidence'].append(fresh_report)
out['fresh_root_spar']=sfresh
balanced=complete_panel(raw,'logs/cash_finish_mixed_comparison.json')
untouched=complete_panel(fresh,'logs/cash_finish_final_random_root.json')
training=complete_panel(single,'logs/cash_finish_mixed_development.json')
assert not {g['seed'] for g in raw}&{g['seed'] for g in fresh}
out.update(champion_seven_scenarios_regulation=stats(raw),champion_three_new_scenarios_regulation=stats(fresh),
    champion_all_ten_scenarios_regulation=stats(raw+fresh),champion_all_ten_scenarios_at_final_cash=stats(balanced+untouched),
    champion_six_development_scenarios_at_final_cash=stats(training),
    champion_cash_replays='Official full-length games are kept. Every opposing clock stop is replaced exactly once, on the same seed and seat, in the separate full-cash panel with a 300-second overage pool.',
    fresh_root_games=fresh,stress=read('logs/cash_stress_final_mixed.json'),original_wool_loss=dict(seed=1050966607,
        ten_day_wool_units=[454,623],ten_day_wool_revenue=[110249,153008],cash=[123358,167965]),
    comparison_sources=['logs/cash_spar_final_random_root.json','logs/cash_finish_mixed_comparison.json','logs/cash_finish_final_random_root.json','logs/cash_finish_mixed_development.json'])
old_same=read('logs/ledger_replay_seed287113_fw.json')[-1]['cash']
new_same=next(g['cash'] for g in single if g['seed']==287113 and g['reason']=='cash')
replay_path='replays/final_ranch_604038540_0.json'
verified_replay=read(replay_path)
assert verified_replay['meta']['end_reason']=='cash' and len(verified_replay['frames'])==719
out['development_matched_seed']={'seed':287113,'previous_cash':old_same,'new_cash':new_same}
out['replayed_final_game']={'file':replay_path,'seed':604038540,'cash':verified_replay['meta']['final_cash'],'ledger':'logs/ledger_verified_final_ranch_604038540_0.json'}
out['standard_opponents_recorded']=stats(find_raw('logs/cash_spar_mixed_regular.json'))
# Both wins in this standalone two-game check must be cash finishes. An opponent
# forfeit scores 100 and every other win scores above 50, which would average above 75.
r=standalone['rows'][0]
assert r['games']==r['w']==2 and 50<r['score']<75 and set(standalone['seeds']).isdisjoint({g['seed'] for g in raw+fresh})
for name,d in [('champion_all_regulation',out['champion_all_ten_scenarios_regulation']),('champion_all_terminal_cash',out['champion_all_ten_scenarios_at_final_cash'])]:
    n=d['completed']; cnt=n+r['games']
    out[name]={'seeds':len(set(g['seed'] for g in raw+fresh))+len(standalone['seeds']),'scheduled':len(raw)+len(fresh)+r['games'],'completed':cnt,
        'more_cash':d['more_cash']+r['w'],'equal_cash':d['same_cash'],'less_cash':d['less_cash'],
        'mean_cash_score':(n*d['mean_cash_score']+r['games']*r['score'])/cnt,
        'mean_margin':(n*d['mean_margin']+r['games']*(r['mine_cash']-r['opp_cash']))/cnt,
        'own_forfeits':d['own_forfeits'],'own_timeouts':d['own_timeouts'],'opponent_forfeits':d['opponent_forfeits']}
out['archive_check']='UTF-8 Python sources matched byte for byte, archive CRC and loader checks passed.'
target.write_text(json.dumps(out,indent=2),encoding='utf8')
print(out['champion_fresh_paired'],out['champion_development_single_seat'],flush=True)
print('regular',[(r['opp'],r['w'],r['d'],r['l'],r['score']) for r in reg['rows']])
print('peak MiB',out['mirror_max_working_set_bytes']/2**20)
print('all regulation',out['champion_all_ten_scenarios_regulation'])
print('all cash',out['champion_all_ten_scenarios_at_final_cash'])
