"""Price the goods a worker can still bring back before the last market closes."""
from collections import Counter
from economy import ITEMS,YIELD,price
from routing import DIST,HOME,Job

def price_jobs(obs,jobs):
    farm=obs['farms'][obs['player']]
    total=Counter(obs['private']['shed'])
    stock=obs['market']['inventory']
    for j in jobs.values():
        t=farm['tiles'][j.cell//10][j.cell%10]
        if ['HARVEST'] in j.ops:
            total[t.get('crop') or YIELD[t['animal']]]+=t['yield_units']
        total['FERTILIZER']+=int(['COLLECT_FERTILIZER'] in j.ops)
    quotes={p:.35*obs['market']['prices'][p]+.65*price(p,stock[p]-10000+.68*total[p]) for p in ITEMS}
    hurdle=max(2,min(20,(len(jobs)-18)*.38))
    for cell,j in list(jobs.items()):
        t=farm['tiles'][cell//10][cell%10]
        product=t.get('crop') or YIELD[t['animal']]
        ops=list(j.ops)
        value=0.
        if ['HARVEST'] in ops:
            units=t['yield_units']
            if ['WATER'] in ops:
                cap=4 if product=='CARROT' else 6
                grown=min(cap-units,2 if t['fertilized_until_day']>=29 else 1)
                if ['FERTILIZE'] in ops:
                    extra=min(2,cap-units)-grown
                    if extra*quotes[product] < quotes['FERTILIZER']+hurdle*1.7:
                        ops.remove(['FERTILIZE'])
                    else:
                        grown+=extra
                        value-=quotes['FERTILIZER']
                if grown*quotes[product] < hurdle:
                    ops.remove(['WATER'])
                    grown=0
                units+=grown
            value+=units*quotes[product]
        if ['COLLECT_FERTILIZER'] in ops:
            if quotes['FERTILIZER']<hurdle:
                ops.remove(['COLLECT_FERTILIZER'])
            else:
                value+=quotes['FERTILIZER']
        if ops and value>0:
            jobs[cell]=Job(cell,ops,value)
        else:
            jobs.pop(cell)

def release_late(agent,positions,obs):
    hour=obs['hour']
    if hour not in (8,12,15,17,19):
        return
    tiles=obs['farms'][obs['player']]['tiles']
    reserved=set()
    removed={}
    for r,(x,y) in zip(agent.routes,positions):
        pos=10*y+x
        time=hour+len(r.need)
        for i in range(r.index,len(r.ops)):
            cell,op=r.ops[i]
            time+=DIST[pos][cell]+1
            if time+DIST[cell][HOME[cell]]+1>23:
                for c,a in r.ops[i:]: removed.setdefault(c,[]).append(a)
                del r.ops[i:]
                break
            reserved.add(cell)
            pos=cell
    reserved.update(j.cell for j in agent.leftover)
    for cell,ops in removed.items():
        if cell in reserved or ['HARVEST'] not in ops: continue
        t=tiles[cell//10][cell%10]
        if not isinstance(t,dict) or not t.get('yield_units'): continue
        p=t.get('crop') or YIELD[t['animal']]
        agent.leftover.append(Job(cell,[['HARVEST']],t['yield_units']*agent.prices[p]))
