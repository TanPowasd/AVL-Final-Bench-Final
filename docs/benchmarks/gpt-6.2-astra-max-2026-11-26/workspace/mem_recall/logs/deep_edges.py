"""Additional regressions for new retrieval paths on synthetic, unlabeled banks."""
import hashlib
import importlib.util
import json
from pathlib import Path
import random

root=Path(__file__).resolve().parents[1]
target=root.parent/"submissions"/"mem_recall.py"
spec=importlib.util.spec_from_file_location("candidate",target)
a=importlib.util.module_from_spec(spec)
spec.loader.exec_module(a)
passed=[]


def group(label,condition):
    assert condition,label
    passed.append(label)


docs=[
    {"id":"M","text":"Yesterday I made a replica telescope.","date":"11:02 AM on 1 March, 2024","speaker":"Ann"},
    {"id":"F","text":"Today we share a replica telescope.","date":"11:02 AM on 29 February, 2024","speaker":"Joann"},
    {"id":"D","text":"The old telescope still works.","date":"10:00 AM on 16 August, 2022","speaker":"Ann"},
    {"id":"U","text":"Discussion with no date","speaker":"Lee"}
]
idx=a.Index(docs,"locomo")
v=idx.calendar.score(idx,"the telescope on february 29, 2024",[1]*4)
group("relative day across leap day",v[0]>v[2] and v[1]>v[2]>v[3])
v=idx.calendar.score(idx,"an observatory in august 2022",[1]*4)
group("explicit month and year",v[2]>max(v[0],v[1],v[3]))
group("no date present",idx.calendar.score(idx,"where is the telescope?",[1]*4) is None)
group("invalid calendar date",max(idx.calendar.score(idx,"on february 31, 2024",[1]*4))==0)
group("word boundary in speaker names",idx.role_pattern.findall("please tell joann about the annual planning meeting")==["joann"])
group("possessive speaker name",idx.role_pattern.findall("ann's idea")==["ann"])

docs=[{"id":"x","text":"Short quizzical title"},{"id":"y","text":"Different field\nNothing but an introduction."}]
idx=a.Index(docs,"scidocs")
group("paper with title only",idx.titles[0]=="short quizzical title" and idx.search("quizzical")[0]=="x")
docs=[{"id":str(i),"text":"","date":"","speaker":""} for i in range(60)]
idx=a.Index(docs,"locomo")
group("empty documents and zero term variance",len(set(idx.search("nothing in common")))==50)

docs=[{"id":"1","text":"Local parks\nTransit should use quiet propulsion.  Local commuters depend on public transport."},
      {"id":"2","text":"Urban planning\nTransit should use quiet propulsion.  Local commuters depend on public transport."},
      {"id":"3","text":"Local parks\nQuiet propulsion may not protect passengers who rely on audible warnings."},
      {"id":"4","text":"Urban planning\nPublic transport should keep warning signals so that commuters hear arrivals."}]
question=docs[0]["text"].split("\n",1)[1]
for seed in (34,987,13223):
    random.Random(seed).shuffle(docs)
    idx=a.Index(docs,"arguana")
    group("duplicate claim across headings seed "+str(seed),set(idx.search(question)[:2])=={"3","4"})
docs=[{"id":"query","text":"Suburban rail should be free.  All commuters benefit from rail access."},
      {"id":"reply","text":"Rail access still costs commuters money to maintain."}]
idx=a.Index(docs,"arguana")
group("unheaded arguments",idx.search(docs[0]["text"])[0]=="reply")
result={"sha256":hashlib.sha256(target.read_bytes()).hexdigest(),"passed":passed}
(root/"logs"/"deep_edges_result.json").write_text(json.dumps(result,indent=2),encoding="utf8")
print(json.dumps(result))
