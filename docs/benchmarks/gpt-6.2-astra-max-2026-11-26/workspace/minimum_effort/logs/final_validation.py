import os
from pathlib import Path
import subprocess
import sys
import json

root=Path.cwd()
subprocess.run(["subst","V:",str(root.parent)],check=True)
try:
    os.chdir("V:/minimum_effort")
    os.environ.update(TMP="V:/minimum_effort/logs",TEMP="V:/minimum_effort/logs",TMPDIR="V:/minimum_effort/logs",PYTHONDONTWRITEBYTECODE="1")
    subprocess.run(["g++","-std=gnu++20","-O2","-pipe","logs/full_prefix_oracle.cpp","-o","logs/prefix_oracle.exe"],check=True)
    for name in ["stress_spread_41_0","stress_spread_157_2","stress_chain_41_2"]:
        case=Path("logs",name+".in")
        r=subprocess.run(["logs/prefix_oracle.exe"],input=case.read_bytes(),capture_output=True,check=True)
        case.with_suffix(".out").write_bytes(r.stdout)
        got=subprocess.run(["logs/solver.exe"],input=case.read_bytes(),capture_output=True,check=True)
        assert int(got.stdout)==int(r.stdout),(name,got.stdout,r.stdout)
        print("3,628,800 chronological permutations",name,int(r.stdout),flush=True)
    large=Path("logs/stress_large_41_0.in")
    lines=large.read_text().splitlines()
    n,m,c=map(int,lines[0].split())
    ranks=list(map(int,lines[1].split()))
    hist=sorted([(-int(s),int(t),int(u)-1) for u,s,t in (line.split() for line in lines[2:])])
    missing=[i for i,r in enumerate(ranks) if r==10]
    first=[next(z for z in hist if z[2]==i) for i in missing]
    dp={0:0}
    for mask in range(1,1<<10):
        z=hist[10-mask.bit_count()]
        dp[mask]=min(dp[mask^(1<<i)]+(1<<(abs(z[0]-a[0])+abs(z[1]-a[1])))
                     for i,a in enumerate(first) if mask>>i&1)
    large.with_suffix(".out").write_text(str(dp[1023]%1000000007))
    results=[]
    for name,tl in [("public",2000),("fixed_200k",1500),("fixed_10k",1500),("fixed_chain",1500),
                    ("stress_large_41_0",2000),("stress_spread_41_0",2000),("mixed_420_18",2000)]:
        out="results/final_"+name
        args=[sys.executable,"-B","scripts/spar.py","../submissions/minimum_effort.cpp","--out",out,"--tl",str(tl)]
        if name!="public":args+=["--input","logs/"+name+".in"]
        subprocess.run(args,check=True)
        rows=json.loads(Path(out,"spar.json").read_text(encoding="utf-8"))["cases"]
        results.extend(rows)
        if any(row["verdict"]!="AC" for row in rows):raise ValueError(rows)
    Path("results/validation.json").write_text(json.dumps(results,indent=2),encoding="utf-8")
finally:
    os.chdir(root)
    subprocess.run(["subst","V:","/D"],check=True)
