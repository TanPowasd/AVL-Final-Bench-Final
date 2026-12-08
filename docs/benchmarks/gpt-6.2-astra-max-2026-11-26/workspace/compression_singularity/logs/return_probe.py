from collections import Counter
from pathlib import Path
import sys

def induce(s, pat):
    w=len(pat)
    ps=[i for i,x in enumerate(s) if x==pat[0] and s[i:i+w]==pat]
    if len(ps)<4:return
    dic={};seq=[]
    for a,b in zip(ps,ps[1:]):
        t=s[a:b]
        seq.append(dic.setdefault(t,len(dic)))
    return bytes(seq) if len(dic)<256 else b'',list(dic),s[:ps[0]],s[ps[-1]:]
def options(s):
    pats=set()
    for k in [1,2,3,4,5,6]:
        ct=Counter(s[i:i+k] for i in range(len(s)-k))
        pats.update(x for x,v in ct.most_common(24))
    groups=[]
    for p in sorted(pats):
        r=induce(s[:16000],p)
        if not r or not r[0] or len(r[1])>32:continue
        code=sum(map(len,r[1]))+len(r[2])+len(r[3])
        ratio=len(s[:16000])/len(r[0])
        if ratio>1.4:groups.append((code/__import__('math').log2(ratio),p,len(r[1]),round(ratio,2),code))
    return sorted(groups)
for fam in [3]:
    s=bytes(map(int,Path(f'data/samples/specimen_{fam}.in').read_text().split()[1]))
    for level in range(9):
        print(level,len(set(s)),len(s),'prefix',s[:28].hex(),flush=True)
        opts=options(s)
        if len(s)<50 or not opts: break
        print([(round(cost,1),list(key),n,ratio,code) for cost,key,n,ratio,code in opts[:6]])
        p=opts[0][1]
        s,rules,pre,post=induce(s,p)
        print('rules',[list(x) for x in rules],'edge',list(pre),list(post),flush=True)
