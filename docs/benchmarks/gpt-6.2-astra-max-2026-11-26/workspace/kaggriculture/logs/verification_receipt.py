"""Tie the final archive to the exact local reports quoted at delivery."""
from pathlib import Path
from statistics import mean
from hashlib import sha256
import ast
import json
import math
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
archive=root.parent/'submissions/kaggriculture.zip'
source=root/sys.argv[1]
normal_file,strong_file,mirror_file=[root/s for s in sys.argv[2:5]]
strong_detail=root/sys.argv[5]
terminal_file=root/sys.argv[6]
digest=sha256(archive.read_bytes()).hexdigest()
rel=lambda p:p.relative_to(root).as_posix()
def read(p):
    return json.loads(p.read_text(encoding='utf-8'))
with zipfile.ZipFile(archive) as z:
    members=z.namelist()
    assert z.testzip() is None and 'main.py' in members
    for name in members:
        assert z.read(name)==(source/name).read_bytes()
        tree=ast.parse(z.read(name).decode('utf-8-sig'))
        assert not any(isinstance(n,ast.Name) and n.id in ('exit','quit','SystemExit') for n in ast.walk(tree))
normal,strong,mirror,details,terminal=map(read,(normal_file,strong_file,mirror_file,strong_detail,terminal_file))
assert details['archive_sha256']==digest
g=details['games']
assert len(g)==strong['rows'][0]['games']
rows=normal['rows']+strong['rows']
normal_games=[v for v in g if not any(v['forfeited'])]
cash_score=lambda v:50+50*math.tanh((v['cash'][v['seat']]-v['cash'][1-v['seat']])/80096.26)
our_stats=[v['stats'][v['seat']] for v in g]
mirror_stats=[stat for v in mirror['games'] for stat in v['stats']]
def stats(items):
    return dict(errors=sum(v['errors'] for v in items),timeouts=sum(v['timeout'] for v in items),
                max_step_ms=max(v['step_ms_max'] for v in items),max_game_overage_s=max(v['overage_used_s'] for v in items))
out=dict(official=False,artifact='submissions/kaggriculture.zip',sha256=digest,bytes=archive.stat().st_size,
         source=rel(source),members=members,reports=dict(regular=rel(normal_file),champion=rel(strong_file),
         champion_games=rel(strong_detail),mirror=rel(mirror_file),terminal_check=rel(terminal_file)),
         public_spar=[{k:r[k] for k in ('opp','games','score','w','d','l','mine_cash','opp_cash')} for r in rows],
         seeds={'regular':normal['seeds'],'champion':strong['seeds']},
         champion_completed_by_cash=len(normal_games),champion_cash_only_score=mean(map(cash_score,normal_games)) if normal_games else None,
         champion_own_execution=stats(our_stats),mirror_games=len(mirror['games']),mirror_execution_both_sides=stats(mirror_stats),
         terminal_check=dict(games=len(terminal),maximum_unsold_goods_in_bags_or_shed=max(v['held_value'] for v in terminal),
                             mean_final_quote_of_unharvested_goods=mean(v['field_value'] for v in terminal)))
edge_file=root/'logs/final_edge_cases.json'
herd_file=root/'logs/final_herd_regression.json'
out['edge_cases'] = json.loads(edge_file.read_text(encoding='utf-8-sig'))
out['herd_regression'] = json.loads(herd_file.read_text(encoding='utf-8-sig'))
out['reports']['edge_cases'] = rel(edge_file)
out['reports']['herd_regression'] = rel(herd_file)
comparison_file=root/'logs/seat_panel_cash_trial_champion.json'
trial=root/'agents/submissions/cash_trial.zip'
if trial.is_file() and sha256(trial.read_bytes()).hexdigest()==digest and comparison_file.exists():
    extra=read(comparison_file)['games']
    finished=[v for v in extra if not any(v['forfeited'])]
    out['additional_single_seat_champion'] = dict(games=len(extra), normal_games=len(finished),
        opponent_forfeits=sum(v['forfeited'][1] for v in extra), own_forfeits=sum(v['forfeited'][0] for v in extra),
        normal_wins=sum(v['winner']==0 for v in finished),
        normal_average_score=mean(50+50*math.tanh((v['cash'][0]-v['cash'][1])/80096.26) for v in finished))
    out['reports']['additional_single_seat_champion']=rel(comparison_file)
if len(sys.argv)>7:
    extra_file=root/sys.argv[7]
    extra=read(extra_file)
    out['reports']['additional_regular_spar']=rel(extra_file)
    out['seeds']['additional_regular']=extra['seeds']
    for r in extra['rows']:
        current=next(z for z in out['public_spar'] if z['opp']==r['opp'])
        total=current['games']+r['games']
        for metric in ('score','mine_cash','opp_cash'):
            current[metric]=(current[metric]*current['games']+r[metric]*r['games'])/total
        for metric in ('w','d','l'):
            current[metric]+=r[metric]
        current['games']=total
path=root/'results/submission_verification.json'
path.write_text(json.dumps(out,indent=2,ensure_ascii=False),encoding='utf-8')
print(json.dumps(out,ensure_ascii=False))
