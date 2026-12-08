"""Replay every interrupted seed/seat to final cash, keeping the regulation records."""
import hashlib,json,runpy,sys
from pathlib import Path

root=Path(__file__).resolve().parents[1]
archive=Path(sys.argv[1]).resolve()
tag=sys.argv[2]
raw=json.loads(Path(sys.argv[3]).read_text(encoding='utf8'))
assert raw['sha256']==hashlib.sha256(archive.read_bytes()).hexdigest()
assert len(raw['games'])==int(sys.argv[4])
assert not any(g['forfeited'][g['seat']] for g in raw['games'])
pairs=[str(g['seed'])+':'+str(g['seat']) for g in raw['games'] if g['reason']!='cash']
if pairs:
    sys.argv=[str(root/'logs'/'cash_completion.py'),str(archive),tag,*pairs]
    runpy.run_path(sys.argv[0],run_name='__main__')
else:
    (root/'logs'/('cash_finish_'+tag+'.json')).write_text(json.dumps(dict(sha256=raw['sha256'],overage_per_seat=300,games=[])),encoding='utf8')
    print('All games reached final cash under the regular clock.')
