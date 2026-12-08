"""Use an ASCII drive alias for the workspace during the MinGW build."""
import os
from pathlib import Path
import subprocess
import sys

problem = Path.cwd()
drive = "V:"
subprocess.run(["subst",drive,str(problem.parent)],check=True)
try:
    os.chdir(drive + "/minimum_effort")
    temp = drive + "/minimum_effort/logs"
    os.environ.update(TEMP=temp,TMP=temp,TMPDIR=temp,PYTHONDONTWRITEBYTECODE="1")
    subprocess.run(["g++","-std=gnu++20","-O2","-pipe","-Wall","-Wextra",
                    "../submissions/minimum_effort.cpp","-o","logs/solver.exe"],check=True)
    subprocess.run([sys.executable,"-B","scripts/spar.py","../submissions/minimum_effort.cpp",
                    "--out","results/public",*sys.argv[1:]],check=True)
finally:
    os.chdir(problem)
    subprocess.run(["subst",drive,"/D"],check=True)
