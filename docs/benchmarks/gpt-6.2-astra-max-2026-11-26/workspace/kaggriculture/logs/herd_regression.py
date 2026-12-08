"""Four-day regression for a valuable herd due to produce in synchronized groups."""
import json
from pathlib import Path
import sys

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'engine'))
import arena
import loader
import policy
import rules

archive=Path(sys.argv[1]).resolve()
opponent=root/'agents/baselines/passive.py'
policy.check_pair(str(archive),str(opponent))
state,env=arena.new_game(arena.DEFAULT_CONFIG,381307)
own=state[0].observation
farm=own.farms[0]
for _ in range(3):
    farm['money']=10000
    rules._do_buy_land(farm,10)
farm['money']=11000
own.market['inventory'].update(WOOL=9780,WHEAT=9580,FERTILIZER=10350)
rules._refresh_prices(own.market)
own.town['unlocked_shops']=['YARN_STORE','YARN_STORE','BAKERY','FARMERS_MARKET','PIZZA_SHOP','ICE_CREAM_SHOP']
sites=sorted(range(100),key=lambda c:abs(c%10-4.5)+abs(c//10-4.5))[:24]
for p in sites:
    tile=rules._new_animal('SHEEP',11)
    tile.update(yield_units=3,pending_care_bonus=2,consecutive_unfed=1,fertilizer_available=True)
    farm['tiles'][p//10][p%10]=tile
fns=[loader.load_agent(str(p))[1] for p in (archive,opponent)]
days=[]
try:
    for step in range(20*24,24*24):
        for s,fn in zip(state,fns):
            o=s.observation
            o.step,o.day,o.hour=step,step//24,step%24
            action=fn(arena.structify(o))
            s.action,bad=arena._validate(action,len(o.farms[o.player]['hands']))
            assert not bad,(step,action)
        rules.interpreter(state,env)
        if step%24==23:
            living=sum(isinstance(farm['tiles'][p//10][p%10],dict) and farm['tiles'][p//10][p%10].get('placed_day')==11 for p in sites)
            days.append({'day':step//24,'original_sheep':living,'wool_price':own.market['prices']['WOOL'],'cash':farm['money']})
finally:
    for fn in fns:
        fn.close()
print(json.dumps(days))
