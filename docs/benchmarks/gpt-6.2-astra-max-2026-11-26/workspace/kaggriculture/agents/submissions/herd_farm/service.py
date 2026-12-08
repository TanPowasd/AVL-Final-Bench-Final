"""Choose the level of service a standing crop or a mature animal can repay."""
from collections import Counter
from economy import ANIMALS, CROPS, FIRST, INTERVAL, ITEMS, YIELD, crop_age
from routing import DIST,FIB,HOME,Job


RETIRE_COST = 1.
REPLANT = .55


def animal_service(obs,fc,last_crew):
    day=obs['day']
    farm=obs['farms'][obs['player']]
    if day < 7 or day > 26 or not fc.contested:
        return {},2.
    crew=min(15,max(5,last_crew))
    hour_cost = .7 + .5*(FIB[crew-1]+FIB[max(0,crew-2)])/20
    outside = min(55,max(0,max(fc.project_score(k) for k in CROPS+ANIMALS))) * .48
    density = fc.plots/(25*len(farm['unlocked_quadrants']))
    outside *= max(0,min(1,(density-.55)/.35))
    prices=obs['market']['prices']
    def value(p):
        path=fc.p[p][1:7]
        return .40*prices[p]+.43*sum(path)/len(path)+.17*max(path)
    wheat=value('WHEAT')
    fert=value('FERTILIZER')
    profiles={}
    retire=[]
    for y,row in enumerate(farm['tiles']):
        for x,t in enumerate(row):
            if not isinstance(t,dict) or not t.get('animal'):
                continue
            k=t['animal']
            age=day-t['placed_day']
            if age<FIRST[k]:
                continue
            cell=y*10+x
            p=value(YIELD[k])
            interval=INTERVAL[k]
            travel=.17*DIST[cell][HOME[cell]]
            labor=hour_cost*RETIRE_COST
            manure=max(0,fert-labor)
            full=(1+1/interval)*p + manure-wheat-labor*(2.45+travel+1/interval)
            light=p/interval+manure-.54*wheat-labor*(1.20+travel+.52/interval)
            if full < light+4:
                profiles[cell]='light'
            if max(full,light)<outside-9 and (day+3<29 or p<20):
                retire.append((max(full,light)-outside+2*t.get('pending_care_bonus',0),cell))
    # Commit progressively so that next morning's market can change the decision.
    for _,cell in sorted(retire)[:max(2,min(8,fc.animals//4))]:
        profiles[cell]='retire'
    return profiles,hour_cost


def reclaim(obs,fc,free,jobs,cash):
    day=obs['day']
    if not REPLANT or not fc.contested or not 5<=day<=24 or len(free)>=7 or cash<800:
        return
    farm=obs['farms'][obs['player']]
    free_cells={c for c,_ in free}
    alternative = max(fc.project_score(k) for k in CROPS+ANIMALS)
    if alternative < 32:
        return
    candidates=[]
    for y,row in enumerate(farm['tiles']):
        for x,t in enumerate(row):
            cell=10*y+x
            if cell in free_cells or not isinstance(t,dict) or t.get('crop') not in ('TOMATO','STRAWBERRY','MELON'):
                continue
            c=t['crop']
            age=day-t['planted_day']
            left=min(29-day,crop_age(c,fc.fertilizer[c])-age)
            if left<2:
                continue
            flows={p:[0.]*fc.n for p in (c,'FERTILIZER')}
            fc.add_existing(flows,c,t['planted_day'],t,.94,True)
            ready=t['yield_units'] if age>=FIRST[c] else 0
            residual=sum(q*fc.p[p][i] for p in flows for i,q in enumerate(flows[p]))
            residual-=ready*fc.p[c][0]
            gain=REPLANT * alternative * left - residual - 45
            if gain>0:
                candidates.append((gain,cell,c,flows,ready))
    affected=set()
    for _,cell,c,flows,ready in sorted(candidates,reverse=True)[:min(5,7-len(free))]:
        free.append((cell,{'kind':'SPENT'}))
        if ready:
            jobs[cell]=Job(cell,[['HARVEST']],max(35,ready*obs['market']['prices'][c]),2)
        else:
            jobs.pop(cell,None)
        for p,path in flows.items():
            if p==c:
                path[0]-=.94*ready
            for i,v in enumerate(path):
                fc.ours[p][i]-=v
            affected.add(p)
    if affected:
        fc.cash_cache.clear()
        for p in affected:
            fc.refresh(p)
            fc.base_margin[p]=fc.expected_margin(p,())
