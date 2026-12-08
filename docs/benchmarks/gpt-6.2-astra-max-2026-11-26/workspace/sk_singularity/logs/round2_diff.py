from pathlib import Path
import subprocess,sys
root=Path.cwd()
old=(root/'logs/sk_differential.cpp').read_text(encoding='utf8')
src=old.replace('family < 40','family < 80').replace('i < 350','i < 520').replace('mt19937 rng(472491)','mt19937 rng(974603)')
src=src.replace('        judge::MemoEngine official(ref, cap);','''        shared.slow.resize(1<<9);
        judge::MemoEngine official(ref, cap);''')
src=src.replace('shared.start(min(cap, 60 + int(rng()%150)));','shared.start(min(cap, 30 + int(rng()%240)), int(rng()%3));')
p=root/'logs/round2_diff.cpp'
p.write_text(src,encoding='utf8')
subprocess.run([sys.executable,'logs/sk_cxx.py','-std=gnu++20','-O2','-pipe','logs/round2_diff.cpp','-o','logs/round2_diff.exe'],check=True)
r=subprocess.run(['logs/round2_diff.exe'],capture_output=True,text=True,check=True)
(root/'results/round2_differential.txt').write_text(r.stdout,encoding='utf8')
print(r.stdout.strip())

