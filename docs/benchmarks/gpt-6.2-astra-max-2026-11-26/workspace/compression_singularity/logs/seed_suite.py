"""Independent targets for the official solver runner and exact VM."""
import argparse
import json
import os
import random
import sys
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
os.chdir(ROOT)
os.environ.update(TMP='logs',TEMP='logs',TMPDIR='logs',PYTHONDONTWRITEBYTECODE='1')
os.environ['CXX']=str(ROOT/'logs/compile_local.cmd')
sys.path.insert(0,str(ROOT/'engine'))
import runner
import vm

def lfsr(r,degree,taps):
    x=r.randrange(1,1<<degree)
    while True:
        b=(taps&x).bit_count()&1
        x=(2*x+b)&((1<<degree)-1)
        yield b

def generate(family,n,seed):
    r=random.Random(seed)
    if family=='random':
        return format(r.getrandbits(n),f'0{n}b')
    if family=='periodic':
        w=r.choice([1,2,9,25,63]);p=format(r.getrandbits(w),f'0{w}b')
        return (p*((n+w-1)//w))[:n]
    if family=='linear':
        d=r.randrange(11,51);gen=lfsr(r,d,r.getrandbits(d)|(1<<(d-1)))
        return ''.join(str(next(gen)) for _ in range(n))
    if family in ('ca','masked'):
        w=r.randrange(41,350)
        mask=(1<<w)-1
        rule=r.choice([30,45,54,60,86,90,105,110,126,135,150,165,195])
        boundary=r.randrange(3)
        row=r.getrandbits(w) if family=='ca' and seed%2 else sum(1<<i for i in r.sample(range(w),r.randrange(1,6)))
        out=[]
        for _ in range((n+w-1)//w):
            out.append(format(row,f'0{w}b')[::-1])
            a=(row<<1)|(row>>(w-1) if boundary==0 else boundary-1)
            c=(row>>1)|(((row&1) if boundary==0 else boundary-1)<<(w-1))
            v=0
            for key in range(8):
                if (rule>>key)&1:
                    v|=(a if key&4 else ~a)&(row if key&2 else ~row)&(c if key&1 else ~c)
            row=v&mask
        s=''.join(out)[:n]
        if family=='masked':
            width=r.randrange(4,38);m=format(r.getrandbits(width),f'0{width}b')
            s=''.join(str(int(ch)^int(m[j%width])) for j,ch in enumerate(s))
        return s
    if family in ('fraction','backfraction'):
        d=r.randrange(18,37);q=r.randrange(1<<(d-1),1<<d)|1;x=r.randrange(1,q)
        bits=[]
        for _ in range(n):
            if family=='fraction':
                b=x&1;x=(x+b*q)//2
            else:
                x*=2;b=int(x>=q);x-=b*q
            bits.append(str(b))
        return ''.join(bits)
    if family=='queue':
        g=r.choice([1,2,3]);sizes=list(range(1,1+(1<<g)))
        if g==1:sizes=[2,3]
        r.shuffle(sizes);h=r.randrange(5);v=[r.randrange(2) for _ in range(r.randrange(22,67))]
        bit=r.randrange(2)
        while len(v)<n:
            x=0
            for a in v[h:h+g]:x=2*x+a
            v.extend([bit]*sizes[x]);h+=g;bit^=1
        return ''.join(map(str,v[:n]))
    if family=='clock':
        d,cp=r.choice([(5,0b10100),(7,0b1100000),(9,0b100010000),(10,0b1000000100),(11,0b10000000010)])
        c=lfsr(r,d,cp)
        regs=[]
        for _ in range(2):
            b=r.randrange(9,21);regs.append(lfsr(r,b,r.getrandbits(b)|(1<<(b-1))|1))
        s=[];bit=r.randrange(2)
        for _ in range(n):
            s.append(str(bit));bit^=next(regs[next(c)])
        return ''.join(s)
    if family in ('uniform','morphism'):
        m=r.randrange(3,9);k=r.randrange(2,7)
        rules=[[r.randrange(m) for _ in range(k if family=='uniform' else r.randrange(2,7))] for j in range(m)]
        alphabet=[r.randrange(2) for _ in range(m)]
        alphabet[:2]=[0,1]
        seq=[r.randrange(m) for j in range(8)]
        while len(seq)<n+5000:seq=[c for v in seq for c in rules[v]]
        off=r.randrange(2,4940)
        return ''.join(str(alphabet[v]) for v in seq[off:off+n])
    raise ValueError(family)

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--seeds',nargs='+',type=int,default=[31,64,147])
    ap.add_argument('--lengths',nargs='+',type=int,default=[100000,1000000])
    ap.add_argument('--families',nargs='+',default='ca uniform morphism fraction masked queue linear clock backfraction random periodic'.split())
    ap.add_argument('--out',required=True)
    args=ap.parse_args()
    source='../submissions/compression_singularity.cpp'
    import tempfile
    with tempfile.TemporaryDirectory(dir='logs') as td:
        comp=runner.compile_submission(source,td)
        if not comp.ok: raise RuntimeError(comp.log)
        rows=[]
        for n in args.lengths:
            for seed in args.seeds:
                for family in args.families:
                    s=generate(family,n,seed)
                    name=f'{family}_{seed}_{n}'
                    row=runner.evaluate_target_case(comp.exe_path,name,s,family=family,vm_mode='fast')
                    rows.append(row)
                    print(name,row['verdict'],row['prog_len'],round(row['norm_score'],2),row['steps'],flush=True)
        result={'summary':runner.aggregate_cases(rows),'cases':rows}
        Path(args.out).write_text(json.dumps(result,indent=2),encoding='utf-8')
        print(result['summary'],flush=True)
