from pathlib import Path
import subprocess
import sys

def build(src, out):
    subprocess.run([sys.executable,"logs/sk_cxx.py","-std=gnu++20","-O2","-pipe",src,"-o",out],check=True)

build("logs/sk_opt8.cpp","logs/sk_opt8.exe")
build("../submissions/sk_singularity.cpp","logs/sk_opt_solver.exe")
cases = [
    (2,2,384,"(1 (1 0))","1","(SK)"),
    (3,1,256,"((2 0) (1 0))","0","-"),
    (4,2,384,"((K 1) (0 3))","((0 1) 0)","(KS)"),
    (1,3,128,"(S 0)","1","(SS)"),
]
lines=[]
for a,b,cap,lhs,rhs,req in cases:
    data=f"8 {a} {b} {cap} 1500\n{lhs}\n{rhs}\n{req}\n"
    output=subprocess.run(["logs/sk_opt_solver.exe"],input=data,capture_output=True,text=True,check=True).stdout.strip()
    data=f"{a} {b} {cap}\n{lhs}\n{rhs}\n{req}\n{output}\n"
    row=subprocess.run(["logs/sk_opt8.exe"],input=data,capture_output=True,text=True,check=True).stdout.strip()
    lines.append(f"{a},{b} {lhs} / {rhs} required={req} {row}")
print("\n".join(lines))
Path("results/sk_small_optima.txt").write_text("\n".join(lines)+"\n",encoding="utf-8")
