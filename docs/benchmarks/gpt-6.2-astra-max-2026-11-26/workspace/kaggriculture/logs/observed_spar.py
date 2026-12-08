"""Execute the supplied spar script and record its unchanged referee return values."""
import hashlib
import json
from pathlib import Path
import runpy
import sys

root=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(root/'scripts'),str(root/'engine')]
import arena

tag=sys.argv.pop(1)
path=Path(sys.argv[1]).resolve()
digest=hashlib.sha256(path.read_bytes()).hexdigest()
out=root/'logs'/('cash_spar_'+tag+'.json')
games=[]
original=arena.play_game
replay_written=False
def logged(*args,**kwargs):
    global replay_written
    seat=len(games)%2
    rec=None
    if tag=='final_random_root' and not replay_written:
        import replay
        labels=['submission','public champion'] if seat==0 else ['public champion','submission']
        rec=replay.ReplayRecorder(kwargs.get('cfg',{}),[],args[1],delta=True,labels=labels)
        kwargs['recorder']=rec
    game=original(*args,**kwargs)
    if rec and game['reason']=='cash':
        rec.save(str(root/'replays'/('final_ranch_'+str(game['seed'])+'_'+str(seat)+'.json')),game)
        replay_written=True
    games.append(dict(seat=seat,**game))
    out.write_text(json.dumps(dict(archive=path.name,sha256=digest,games=games),indent=1),encoding='utf8')
    print(game['seed'],seat,game['cash'][seat],game['cash'][1-seat],game['reason'],game['stats'][seat]['errors'],flush=True)
    return game

arena.play_game=logged
sys.argv[0]=str(root/'scripts/spar.py')
runpy.run_path(sys.argv[0],run_name='__main__')
