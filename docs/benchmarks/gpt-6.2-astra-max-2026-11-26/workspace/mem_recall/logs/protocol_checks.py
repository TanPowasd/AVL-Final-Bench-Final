"""Independent stdin/stdout and corpus-reset checks for the actual submission."""
import ast
import hashlib
import json
import os
from pathlib import Path
import random
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
target = root.parent/"submissions"/"mem_recall.py"
source = target.read_bytes()
tree = ast.parse(source.decode("utf-8"))
imports = sorted({a.name for n in ast.walk(tree) if isinstance(n, ast.Import) for a in n.names}
                 | {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)})
assert set(imports) <= {"array","collections","datetime","functools","heapq","json","math","operator","re","sys","unicodedata","zlib"}
messages, checks = [], []
bank_no = 0


def bank(name, docs):
    global bank_no
    bank_no += 1
    messages.append(dict(type="memory",set=name,bank_id=str(bank_no),docs=docs))
    checks.append(None)
    return {d["id"] for d in docs}


def query(q, valid, top=None, expect=(), label=""):
    messages.append(dict(type="query",bank_id=str(bank_no),qid=str(len(messages)),question=q))
    checks.append((valid,top,expect,label))


empty = bank("scidocs",[])
query("words",empty)
query("",empty)
target_id = '书架/"甲"'
docs = [{"id":f"条目-{i}", "text":f"音乐节现场 第{i}场 钢琴独奏"} for i in range(70)]
docs.append({"id":target_id,"text":"龙舟水上接力赛 龙舟竞速"})
for seed in (7,233,991):
    perm = docs.copy()
    random.Random(seed).shuffle(perm)
    ids = bank("VideoRetrieval",perm)
    query("龙舟接力赛",ids,target_id,label="permutation")
    query("~~~",ids,label="empty-terms")
    query("missingtoken",ids)
papers = [{"id":"δ", "text":"Isolatum\nQuorblux velphogen"}]
papers += [{"id":f"p{i}", "text":f"Paper {i}\nshared radiance spectrum band theory" if i<8 else
           f"Paper {i}\nfield orbit astronomy galaxy"} for i in range(1,19)]
ids = bank("nfcorpus",papers)
query("quorblux",ids,"δ")
query("XXXXXQQQ",ids)
query("...",ids)
ids = bank("locomo",[
    {"id":"turn/a","speaker":"Mira","date":"1 pm on 8 April, 2025","text":"I put my telescope on the balcony yesterday."},
    {"id":"turn/b","speaker":"Lee","date":"1 pm on 8 April, 2025","text":"Did it let you see the planets?"},
])
query("When did Mira put her telescope on the balcony?",ids,"turn/a")
items = [{"id":f"misc:{i}","text":"At 2025-03-03 16:00:00, at the gate,\nAction: I checked a map.","date":"2025-03-03"} for i in range(20)]
for key,event in (("flute","I played a silver flute"),("road","I repaired the bridge"),("letter","I posted a letter")):
    items.append({"id":key,"text":"At 2025-03-04 10:23:00, at home,\nAction: "+event,"date":"2025-03-04"})
ids = bank("kmb",items)
query("Arrange in chronological order:\nA. played the flute\nB. repaired the bridge\nC. posted a letter",ids,expect=("flute","road","letter"))
ids = bank("membench",[
    {"id":str(i),"text":"User: My cousin is "+str(140+i*4)+" cm tall.; Assistant: Thanks for telling me.","date":"08:15 AM on Tuesday 01 October, 2024"} for i in range(10)
])
query("How many people are taller than 160 centimeters?",ids,expect=("9","8"))
ids = bank("arguana",[{"id":str(i),"text":"Education\n"+t} for i,t in enumerate([
    "A paper notebook can be shared.  Students share their sketches on paper.",
    "Paper cannot be shared with distant students as easily as a digital notebook.",
    "Reading improves memory.  A library gives students access to textbooks.",
    "Reading something once is not enough to remember it.",
])])
query("A paper notebook can be shared.  Students share their sketches on paper.",ids,"1")
query("... ",ids)
ids = bank("hive",[{"id":"last","text":"## 第一章 夜航\n夜色降临。","chapter":"part"}])
query("第一章讲了什么？",ids,"last")
ids = bank("DuRetrieval",[{"id":"single","text":""}])
query("",ids,"single")
messages.append({"type":"end"})

p = subprocess.run([sys.executable,"-B","-X","utf8",str(target)],
        input="".join(json.dumps(m,ensure_ascii=False)+"\n" for m in messages),
        capture_output=True,text=True,encoding="utf-8",timeout=65,
        env={**os.environ,"PYTHONHASHSEED":"0","PYTHONDONTWRITEBYTECODE":"1"})
assert p.returncode==0,p.stderr
out = [json.loads(line) for line in p.stdout.splitlines()]
assert len(out)==len(checks),(len(out),len(checks))
perms = {}
for answer,check in zip(out,checks):
    if check is None:
        assert answer=={}
        continue
    valid,top,expected,label=check
    rank=answer["ranking"]
    assert isinstance(rank,list) and len(rank)==min(50,len(valid))
    assert len(set(rank))==len(rank) and all(isinstance(i,str) and i in valid for i in rank)
    if top is not None:
        assert rank[0]==top,(top,rank)
    assert set(expected)<=set(rank[:10]),(expected,rank)
    if label:
        assert perms.setdefault(label,rank)==rank
record={"banks":bank_no,"queries":sum(c is not None for c in checks),"shuffle_seeds":[7,233,991],
        "sha256":hashlib.sha256(source).hexdigest(),"bytes":len(source),"imports":imports,"passed":True}
(root/"logs"/"protocol_result.json").write_text(json.dumps(record,indent=2),encoding="utf-8")
print(json.dumps(record))
