from pathlib import Path
import os,subprocess,sys
os.environ.update(TMP='logs',TEMP='logs',TMPDIR='logs')
s=Path('../submissions/compression_singularity.cpp').read_text()
s=s.replace('offer(t.p+literal(post));','if(stats++<12) cerr<<" bfs "<<root.size()<<" skip "<<skip<<" bytes "<<shorten(t.p+literal(post)).size()<<"\\n"; offer(t.p+literal(post));')
s=s.replace('string best;','int stats=0; string best;')
s=s.replace('const auto& model=models[i];','const auto& model=models[i]; cerr<<" model "<<model.size<<" states "<<model.rules.size()<<"\\n";')
s=s.replace('offer(move(p));\n}\nbool cellular', 'cerr<<" ca init "<<init.p.size()<<" step "<<body.p.size()<<" rem "<<rem<<" seed "<<count(s.begin(),s.begin()+w,\'1\')<<"\\n"; offer(move(p));\n}\nbool cellular')
s=s.replace('p+=literal(suffix);\n    offer(move(p));','p+=literal(suffix);\n    if(stats++<24) cerr<<" table "<<shorten(p).size()<<" ROM "<<rom.size()<<" packed "<<packed.size()<<" direct "<<direct.p.size()<<" work "<<work.size()<<" jobs "<<tasks.size()<<"\\n";offer(move(p));')
src=Path('logs/inspect_copy.cpp');src.write_text(s,encoding='utf-8')
subprocess.run([sys.executable,'-B','logs/compile_local.py','-std=gnu++20','-O2','-pipe',str(src),'-o','logs/inspect_copy.exe'],check=True)
for name in sys.argv[1:]:
    p=subprocess.run(['logs/inspect_copy.exe'],input=Path(f'data/samples/specimen_{name}.in').read_bytes(),capture_output=True)
    print(name,p.stderr.decode(),len(p.stdout.rstrip()),flush=True)
