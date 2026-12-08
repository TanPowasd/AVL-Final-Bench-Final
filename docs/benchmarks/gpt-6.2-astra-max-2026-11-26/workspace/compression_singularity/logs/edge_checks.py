"""Exact official VM checks for short inputs, boundaries and near misses."""
import itertools
import json
import random
import tempfile
from pathlib import Path
from seed_suite import generate, lfsr, runner

def cases():
    for n in range(1,6):
        for word in itertools.product('01',repeat=n):
            s=''.join(word)
            yield 'short_'+s,s
    n=100003
    for w in ['0','1','01','11001','0000000000001']:
        yield 'prime_period_'+w,(w*(n//len(w)+1))[:n]
    for family in ('ca','masked','uniform','morphism','fraction','backfraction','linear','clock','queue','periodic'):
        s=generate(family,n,821)
        for pos in (0,n-5,n//2):
            yield family+'_flip_'+str(pos),s[:pos]+str(1-int(s[pos]))+s[pos+1:]
    for n in [100000,1000000]:
        r=random.Random(n+19)
        for mask in [0xe08,0x1053]:
            c=lfsr(r,mask.bit_length(),mask)
            a=lfsr(r,17,0x16001)
            b=lfsr(r,19,0x47203)
            out=[]
            bit=0
            for _ in range(n):
                out.append(str(bit))
                bit^=next(b if next(c) else a)
            yield f'long_clock_{mask}_{n}',''.join(out)
    for n in (99991,1000000):
        r=random.Random(n)
        for freq in [3,20]:
            s=['0']*n
            for i in r.sample(range(n),freq):s[i]='1'
            yield f'sparse_{n}_{freq}',''.join(s)
    for size in (100000,1000000):
        x=generate('ca',size+137,147)
        yield 'cropped_ca_'+str(size),x[137:]

with tempfile.TemporaryDirectory(dir='logs') as td:
    comp=runner.compile_submission('../submissions/compression_singularity.cpp',td)
    if not comp.ok:raise RuntimeError(comp.log)
    rows=[]
    for name,s in cases():
        row=runner.evaluate_target_case(comp.exe_path,name,s,vm_mode='fast')
        print(name,row['verdict'],row['prog_len'],row['steps'],flush=True)
        rows.append(row)
    summary=runner.aggregate_cases(rows)
    Path('results/edge_checks.json').write_text(json.dumps({'summary':summary,'cases':rows},indent=2))
    print(summary,flush=True)
