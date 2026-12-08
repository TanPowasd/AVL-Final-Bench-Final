"""Measure the submitted child on large public banks using the contest protocol."""
import ctypes
from ctypes import wintypes
import hashlib
import json
import pathlib
import random
import statistics
import sys

root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"engine"))
import runner


class Counters(ctypes.Structure):
    _fields_=[("cb",wintypes.DWORD),("PageFaultCount",wintypes.DWORD)]+[
        (k,ctypes.c_size_t) for k in ("PeakWorkingSetSize","WorkingSetSize",
        "QuotaPeakPagedPoolUsage","QuotaPagedPoolUsage","QuotaPeakNonPagedPoolUsage",
        "QuotaNonPagedPoolUsage","PagefileUsage","PeakPagefileUsage")]


def memory(proc):
    counters=Counters()
    counters.cb=ctypes.sizeof(counters)
    ok=ctypes.windll.psapi.GetProcessMemoryInfo(wintypes.HANDLE(int(proc._handle)),ctypes.byref(counters),counters.cb)
    return round(counters.PeakWorkingSetSize/(1024**2),1) if ok else None


path=(root/sys.argv[1]).resolve()
out={"sha256":hashlib.sha256(path.read_bytes()).hexdigest(),"banks":{}}
for name in ("kmb","arguana","MedicalRetrieval","MMarcoRetrieval","nfcorpus","scidocs","VideoRetrieval"):
    ds=runner.load_sets(str(root/"data"/"dev"),{name})[name]
    bank=max(ds["banks"],key=lambda b:sum(len(v["text"]) for v in b["docs"]))
    questions=[q for q in ds["questions"] if q["bank_id"]==bank["bank_id"]]
    bank_id,docs,orig,qs=runner._prepare_bank_view(name,ds["group"],0,bank,questions,random.Random(9517))
    queries=sorted((q["question"] for _,q in qs),key=len,reverse=True)[:6]
    queries.extend(q["question"] for _,q in qs[:2])
    chars=sum(len(d["text"]) for d in docs)
    bot=runner.Bot(str(path))
    try:
        ok,_,init=bot.ask({"type":"memory","set":name,"bank_id":bank_id,"docs":docs},runner.mem_limit(chars))
        assert ok,(name,"memory")
        times=[]
        for j,q in enumerate(queries):
            ok,result,sec=bot.ask({"type":"query","bank_id":bank_id,"qid":str(j),"question":q},runner.STEP_LIMIT)
            assert ok and len(set(result["ranking"]))==len(result["ranking"]),(name,"query",sec)
            times.append(sec)
        out["banks"][name]={"documents":len(docs),"build_seconds":round(init,3),"build_limit":runner.mem_limit(chars),
                "queries":len(queries),"max_query":round(max(times),4),"median_query":round(statistics.median(times),4),
                "peak_working_set_mib":memory(bot.p)}
        print(name,out["banks"][name],flush=True)
    finally:
        bot.close()
(root/"logs"/"deep_resources_result.json").write_text(json.dumps(out,indent=2),encoding="utf8")
