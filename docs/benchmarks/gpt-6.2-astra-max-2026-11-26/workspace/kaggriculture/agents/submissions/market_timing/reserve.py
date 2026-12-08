"""Value a short feed reserve against the other farm's observed buying hours."""
from economy import price

TRADE_SIZE = 48


class Reserves:
    def __init__(self):
        self.flows = {p:[] for p in ('WHEAT','FERTILIZER')}
        self.position = None

    def record(self, item, external):
        self.flows[item].append(max(-70,min(70,external)))

    def orders(self, obs, shed, need, kept, bags, committed):
        day,hour,step=obs['day'],obs['hour'],obs['step']
        farm=obs['farms'][obs['player']]
        if day < 7 or day>=29 or farm['money']-committed<7500:
            self.position=None
            return []
        room=max(0,90-sum(shed.values())-(bags+8 if hour>=14 else 14))
        if self.position and step<self.position[0]:
            _,p,target=self.position
            kept[p]=max(kept.get(p,0),min(target,max(0,shed[p]-need[p])))
            return []
        self.position=None
        best=None
        for p,history in self.flows.items():
            viable=min(TRADE_SIZE,room+max(0,shed[p]-need[p]),int((farm['money']-committed-6500)/max(1,obs['market']['prices'][p]+12)))
            if viable<8 or len(history)<72:
                continue
            stock=obs['market']['inventory'][p]-10000
            held=max(0,shed[p]-need[p])
            # The average execution price for this block moves with its own size.
            middle=stock+held-viable/2
            demand=0.
            for offset in range(16):
                values=[history[step+offset-24*k] for k in range(1,min(5,day)+1)]
                measured=sum(v*w for v,w in zip(values,(.39,.27,.17,.11,.06)))
                demand-=measured
                gain=price(p,middle-.82*demand)-price(p,middle)
                if gain<1.8:
                    continue
                value=(gain-.6)*viable/(1+.06*offset)
                if best is None or value>best[0]:
                    best=(value,step+offset+1,p,viable)
        if best is None:
            return []
        _,end,p,qty=best
        self.position=(end,p,qty)
        available=max(0,shed[p]-need[p])
        kept[p]=max(kept.get(p,0),min(qty,available))
        buy=min(room,qty-available)
        return [['BUY_PRODUCT',p,buy]] if buy>0 else []
