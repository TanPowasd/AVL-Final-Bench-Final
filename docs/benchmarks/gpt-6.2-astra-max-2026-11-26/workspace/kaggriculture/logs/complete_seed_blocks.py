"""Join completed seat pairs after a local test process was interrupted mid-pair."""
from pathlib import Path
import hashlib
import json
import math
import sys
from statistics import mean

root=Path(__file__).resolve().parents[1]
digest=hashlib.sha256((root.parent/'submissions/kaggriculture.zip').read_bytes()).hexdigest()
prior=root/'logs'/('champion_before_resume_'+digest[:12]+'.json')
recent=root/'logs'/('spar_games_'+digest[:12]+'_champion.json')
retry_result=root/sys.argv[1]
p,r=(json.loads(f.read_text(encoding='utf-8')) for f in (prior,recent))
assert p['archive_sha256']==r['archive_sha256']==digest
retried=json.loads(retry_result.read_text(encoding='utf-8'))
replay_seeds=set(retried['seeds'])
seeds=list(dict.fromkeys(g['seed'] for g in p['games']))
assert len(seeds)==3 and replay_seeds=={seeds[-1]}
assert len(r['games'])==2 and {g['seed'] for g in r['games']}==replay_seeds
games=[g for g in p['games'] if g['seed'] not in replay_seeds]+r['games']
assert len(games)==6 and len({(g['seed'],g['seat']) for g in games})==6
assert all({g['seat'] for g in games if g['seed']==s}=={0,1} for s in seeds)
def score(g):
    i=g['seat']
    if g['forfeited'][i]:
        return 0.
    if g['forfeited'][1-i]:
        return 100.
    return 50+50*math.tanh((g['cash'][i]-g['cash'][1-i])/80096.26)
row={'opp':'champion','games':len(games),'score':mean(map(score,games)),
     'w':sum(g['winner']==g['seat'] for g in games),'d':sum(g['winner']==-1 for g in games),
     'l':sum(g['winner']==1-g['seat'] for g in games),
     'mine_cash':mean(g['cash'][g['seat']] for g in games),'opp_cash':mean(g['cash'][1-g['seat']] for g in games)}
assert abs(mean(map(score,r['games']))-retried['rows'][0]['score'])<1e-9
data={'official':False,'scoring_version':'scoring_v2','max_score':100,'archive_sha256':digest,
      'seeds':seeds,'seed_count':len(seeds),'rows':[row],
      'provenance':[prior.relative_to(root).as_posix(),recent.relative_to(root).as_posix(),retry_result.relative_to(root).as_posix()],
      'recovery':'The last incomplete seat pair was replayed in full. Exactly one game from each seat is included per seed.'}
(root/'results/final_champion_verification.json').write_text(json.dumps(data,indent=2),encoding='utf-8')
(root/'logs/final_champion_complete_games.json').write_text(json.dumps({'archive_sha256':digest,'games':games},indent=2),encoding='utf-8')
print(row)
