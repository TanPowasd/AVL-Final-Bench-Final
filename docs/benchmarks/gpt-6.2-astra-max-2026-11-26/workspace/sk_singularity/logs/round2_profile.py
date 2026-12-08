"""Instrument a scratch copy to count outcomes, time and cost at each screening depth."""
import json
import subprocess
import sys
from pathlib import Path

src=Path("agents/submissions/sk_round2_reference.cpp").read_text(encoding="utf8")
src=src.replace("struct Search {","struct Search {\n uint64_t visits[5]{}, good[5]{}, caps[5]{}, wins[5]{}; uint64_t milestones[5]{};")
src=src.replace("++trials;","++trials; ++visits[stage];")
src=src.replace("int status = root < 0 ? 2 : e.normal(root);","int status = root < 0 ? 2 : e.normal(root); good[stage] += status==0; caps[stage] += status==2;")
src=src.replace("recordTier = stage;","recordTier = stage; ++wins[stage];")
src=src.replace("uint64_t initialWork = effort();","uint64_t initialWork = effort(); const double startMain = chrono::duration<double,milli>(Clock::now()-begin).count(); cerr << \"initial_ms=\" << int(startMain) << \" initial_L=\" << logCount(record) << \" \";")
src=src.replace("search.run();", """search.run();
    cerr << "evaluated/finite/capped/records";
    for(int k=0;k<5;k++) cerr << " " << search.visits[k] << "/" << search.good[k] << "/" << search.caps[k] << "/" << search.wins[k];
    cerr << " nodes_light=" << search.light.allocated << " nodes_heavy=" << search.heavy.allocated
         << " syntax=" << syntax.created << " working=" << syntax.tree.size() << " final_L=" << logCount(search.record) << endl;""")
out=Path("logs/round2_instrumented.cpp")
out.write_text(src,encoding="utf8")
subprocess.run([sys.executable,"logs/sk_cxx.py","-std=gnu++20","-O2","-pipe",str(out),"-o","logs/round2_prof.exe"],check=True)
cases=json.loads(Path("config/practice_suite.json").read_text(encoding="utf8"))["cases"]
for c in cases:
    if c["name"] not in sys.argv[1:]:
        continue
    data=f"{c['N']} {c['a_S']} {c['a_K']} 1000000 5000\n{c['rhs_S']}\n{c['rhs_K']}\n{c['req']}\n"
    r=subprocess.run(["logs/round2_prof.exe"],input=data,capture_output=True,text=True,check=True)
    print(c["name"],r.stderr.strip(),flush=True)
