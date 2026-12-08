from pathlib import Path
import hashlib,json,sys,time
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'engine'))
import loader,arena,rules,policy
archive=Path(sys.argv[1]).resolve()
policy.check_agent_path(str(archive))
rows=[]
for day in (2,7,12,21,29):
    state,env=arena.new_game(arena.DEFAULT_CONFIG,714319)
    o=state[0].observation
    o.day=day;o.hour=0;o.step=24*day
    o.town['unlocked_shops']=['YARN_STORE','PIZZA_SHOP','SMOOTHIE_SHOP','PET_CAFE','FARMERS_MARKET','BRUNCH_SPOT','YARN_STORE','BAKERY'][:day//3]
    for i,f in enumerate(o.farms):
        f['money']=90000;f['unlocked_quadrants']=['NW','NE','SW','SE']
        f['tiles']=[[None for _ in range(10)] for _ in range(10)]
        for pos in range(100):
            if i or day==29:
                if pos%3==0:
                    t=rules._new_animal(('GOOSE','COW','SHEEP')[(pos//3)%3],max(0,day-9))
                    t.update(yield_units=5,consecutive_unfed=1,fertilizer_available=True)
                else:
                    t=rules._new_plant(list(rules.CROPS)[pos%5],max(0,day-10),24)
                    t['yield_units']=4
                f['tiles'][pos//10][pos%10]=t
    fn=loader.load_agent(str(archive))[1]
    try:
        begin=time.perf_counter();action=fn(arena.structify(o));dt=(time.perf_counter()-begin)*1000
        assert not arena._validate(action,0)[1] and dt<1000
        rows.append(dict(day=day,ms=round(dt,1)))
    finally:fn.close()
d=dict(sha256=hashlib.sha256(archive.read_bytes()).hexdigest(),cases=rows)
(ROOT/'logs'/('cash_stress_'+sys.argv[2]+'.json')).write_text(json.dumps(d),encoding='utf8')
print(d,flush=True)
