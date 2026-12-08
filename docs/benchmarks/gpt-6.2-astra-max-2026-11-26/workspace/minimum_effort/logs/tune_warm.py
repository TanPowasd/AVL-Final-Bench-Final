import os
from pathlib import Path
import subprocess
import time

origin=Path.cwd()
subprocess.run(["subst","V:",str(origin.parent)],check=True)
try:
    os.chdir("V:/minimum_effort")
    os.environ.update(TMP="V:/minimum_effort/logs",TEMP="V:/minimum_effort/logs",TMPDIR="V:/minimum_effort/logs")
    base=Path("../submissions/minimum_effort.cpp").read_text()
    for tolerance,passes in [(8,1200),(48,600),(240,400),(96,1200)]:
        src=base.replace("pass<192","pass<"+str(passes)).replace("<=2*scale","<="+str(tolerance)+"*scale")
        Path("logs/warm_variant.cpp").write_text(src)
        subprocess.run(["g++","-std=gnu++20","-O2","-pipe","logs/warm_variant.cpp","-o","logs/warm_variant.exe"],check=True)
        print(tolerance,passes,flush=True)
        for name in ["longshape_4800_1","longshape_9700_0","longshape_9700_1","longshape_9700_2"]:
            t=time.monotonic()
            try:
                p=subprocess.run(["logs/warm_variant.exe"],input=Path("logs",name+".in").read_bytes(),capture_output=True,timeout=3)
                print(name,round(time.monotonic()-t,3),p.stdout.strip(),flush=True)
            except subprocess.TimeoutExpired:print(name,"timeout",flush=True)
finally:
    os.chdir(origin)
    subprocess.run(["subst","V:","/D"],check=True)
