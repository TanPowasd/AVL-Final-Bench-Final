"""Exercise the public action contract and liquidation with deliberately difficult inventories."""
from pathlib import Path
import json
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'engine'))
import arena
import loader
import policy
import rules

archive = str(Path(sys.argv[1]).resolve())
policy.check_agent_path(archive)
rows=[]
def check(name,step,setup):
    state,env = arena.new_game(arena.DEFAULT_CONFIG,481138)
    o = state[0].observation
    o.step,o.day,o.hour = step,step//24,step%24
    f=o.farms[0]
    setup(f,o.private)
    label,fn=loader.load_agent(archive)
    try:
        action=fn(arena.structify(o))
    finally:
        fn.close()
    validated,bad=arena._validate(action,len(f['hands']))
    assert not bad and len(action['market'])<=10,name
    json.dumps(action,allow_nan=False)
    state[0].action=validated
    state[1].action=arena._pass_shape(0)
    rules.interpreter(state,env)
    if name=='last-turn-capacity':
        assert f['money']==sum(rules.market_price('WOOL',10000+i) for i in range(96))+sum(rules.market_price('MILK',10000+i) for i in range(4)),(f['money'],action)
        assert not any(o.private['shed'].values()), action
    if name=='last-turn-barn':
        assert f['money'] > 2000 and not any(o.private['shed'].values()),action
    if name=='last-approach':
        assert action['farmer']==['WEST'],action
    rows.append({'case':name,'farmer':action['farmer'],'hands':len(action['hands']),'orders':len(action['market']),'post_cash':f['money']})
def broke(f,private):
    f['money']=0
def crowded(f,private):
    f['tiles']=[[{'kind':'WEED'} for x in range(10)] for y in range(10)]
    f['unlocked_quadrants']=['NW','NE','SW','SE']
    private['shed']['FERTILIZER']=100
    f['money']=0
def at_barn(f,private):
    f['money']=0
    f['hands']=[[5,4],[4,5]]
    f['hires_today']=2
    private['inventories']=[{'WOOL':5},{'MILK':6},{'MELON':4}]
def full_barn(f,private):
    f['money']=0
    private['shed']['WOOL']=96
    private['inventories']=[{'MILK':9}]
def approaching(f,private):
    f['farmer']=[6,4]
    private['inventories']=[{'MILK':7}]
def herds(f,private):
    f['unlocked_quadrants']=['NW','NE','SW','SE']
    f['tiles']=[[rules._new_animal(('COW','SHEEP','GOOSE')[(x+2*y)%3],3) for x in range(10)] for y in range(10)]
    for row in f['tiles']:
        for t in row:
            t.update(yield_units=4,consecutive_unfed=1,fertilizer_available=True)
    f['money']=1
check('no-money',0,broke)
check('all-weeds-full-shed',24*18,crowded)
check('hungry-herd',24*21,herds)
check('last-turn-capacity',718,full_barn)
check('last-turn-barn',718,at_barn)
check('last-approach',717,approaching)
print(json.dumps(rows))
