"""Run the supplied spar tool and save its unmodified, completed per-game results."""
from pathlib import Path
import hashlib
import json
import sys
from types import SimpleNamespace

root = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
import spar

original = spar.arena
archive = Path(sys.argv[1]).resolve()
digest = hashlib.sha256(archive.read_bytes()).hexdigest()
output = root/'logs'/('spar_games_'+digest[:12]+'_'+sys.argv[2]+'.json')
rows=[]

def record_finished_game(*args,**kwargs):
    # The original referee completes a whole game, including all timing and penalties,
    # before this logger receives its result.
    game = original.play_game(*args,**kwargs)
    seat=len(rows)%2
    rows.append({'seat':seat,**game})
    output.write_text(json.dumps({'archive_sha256':digest,'games':rows},indent=1),encoding='utf-8')
    print('completed',game['seed'],'seat',seat,'cash',game['cash'][seat],game['cash'][1-seat],
          'result',game['reason'],'errors',game['stats'][seat]['errors'],flush=True)
    return game

if __name__ == '__main__':
    spar.arena = SimpleNamespace(isolate_policy_rng=original.isolate_policy_rng,play_game=record_finished_game)
    spar.main()
