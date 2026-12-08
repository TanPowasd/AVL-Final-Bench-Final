from pathlib import Path
from collections import Counter
import sys
def split(s,w):
    ps=[];p=-1
    while (p:=s.find(w,p+1))>=0:ps.append(p)
    if len(ps)<35:return
    lookup={};ids=bytearray()
    for i,j in zip(ps,ps[1:]):
        a=s[i:j]
        if a not in lookup:
            if len(lookup)>=29:return
            lookup[a]=len(lookup)
        ids.append(lookup[a])
    return bytes(ids),list(lookup),ps
def canon(s):
    t={};return bytes(t.setdefault(x,len(t)) for x in s)
def markers(s,ks):
    keys=set()
    for k in ks:
        ct=Counter(s[i:i+k] for i in range(min(len(s)-k,6000)))
        keys.update(w for w,v in ct.most_common(24) if v>=3)
    return sorted(keys,key=lambda x:(len(x),x))
def mappings(q,v):
    m=len(set(q));rr=len(set(v))
    if rr!=m:return
    for p in [0,len(v)//5,len(v)*2//3]:
        key=canon(v[p:p+30])
        for j in signatures.get(key,[])[:45]:
            a={};b={};i=0
            while p+i<len(v) and j+i<len(q) and i<600:
                x=v[p+i];y=q[j+i]
                if a.setdefault(x,y)!=y or b.setdefault(y,x)!=x:break
                i+=1
            if i>=min(85,len(v)//3) and len(a)==m:return a
s=bytes(map(int,Path('data/samples/specimen_3.in').read_text().split()[1]))[:50000]
tried=set()
for w in markers(s,[1,2,3,4,5,6,8,10,14,20,26,35,48]):
    v=split(s,w)
    if not v:continue
    q,leaf,pp=v
    if q in tried or len(leaf)<2:continue
    tried.add(q)
    signatures={}
    for j in range(min(len(q)-30,5000)):
        sig=canon(q[j:j+30])
        bucket=signatures.setdefault(sig,[])
        if len(bucket)<60:bucket.append(j)
    for u in markers(q,[1,2,3,4,5,6,8,12]):
        z=split(q,u)
        if not z:continue
        top,rule,r=z
        a=mappings(q,top)
        if a:
            print('found',w.hex(),u.hex(),len(leaf),len(q),len(top),list(map(list,leaf)),list(map(list,rule)),a,flush=True)
            sys.exit(0)
print('none',len(tried))
