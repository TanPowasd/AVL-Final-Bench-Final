"""Summarize paired, completed spar runs for the exact delivered file."""
import hashlib
import json
import pathlib
import statistics
import sys

root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"engine"))
import runner


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(rel):
    d=json.loads((root/"results"/rel/"spar.json").read_text(encoding="utf8"))
    return next(iter(d.values()))


source=root.parent/"submissions"/"mem_recall.py"
old_file=root/"agents"/"submissions"/"deep_reference.py"
assert sha(source)==sha(root/"agents"/"submissions"/"deep_e.py")
out={"scope":"public development data; three permutations of the same banks and questions",
     "submission":"submissions/mem_recall.py","sha256":sha(source),"bytes":source.stat().st_size,
     "original_sha256":sha(old_file),"full_runs":[]}
for i in range(1,len(sys.argv),3):
    seed,before,after=sys.argv[i:i+3]
    a,b=load(before),load(after)
    sets={k:v for k,v in b.items() if not k.startswith("_")}
    assert len(sets)==23
    scored={k:v for k,v in sets.items() if not v["_meta"]["practice_only"]}
    assert len(scored)==18
    diffs={}
    for k,v in scored.items():
        key=v["_meta"]["metric"]
        pre=a[k]["ALL"][key]
        post=v["ALL"][key]
        diffs[k]={"metric":key,"before":pre,"after":post,"gain":round(post-pre,4)}
    meta={key:sum(v["_meta"][key] for v in sets.values()) for key in
          ("n_questions","answered","fouls","timeouts_or_crashes","restarts")}
    assert meta["n_questions"]==meta["answered"] and not any(meta[k] for k in ("fouls","timeouts_or_crashes","restarts"))
    main=b["_macro_dev"]["score"]
    assert main>a["_macro_dev"]["score"]
    row={"seed":int(seed),"before_report":before+"/spar.json","after_report":after+"/spar.json",
         "datasets":len(sets),"scoring_datasets":len(scored),"scored_questions":sum(v["ALL"]["n"] for v in scored.values()),
         **meta,"before":a["_macro_dev"]["score"],"after":main,"gain":round(main-a["_macro_dev"]["score"],4),
         "group_scores":b["_macro_dev"]["groups"],"per_dataset":diffs,
         "individual_sets_improved":sum(x["gain"]>0 for x in diffs.values()),"individual_sets_tied":sum(x["gain"]==0 for x in diffs.values()),
         "individual_sets_lower":sum(x["gain"]<0 for x in diffs.values())}
    out["full_runs"].append(row)
    if int(seed)==184237:
        folded={k:[] for k in (False,True)}
        totals={k:0 for k in folded}
        zeros={}
        for k,ds in scored.items():
            mm={h:[] for h in folded}
            questions=runner.load_sets(str(root/"data"/"dev"),{k})[k]["questions"]
            p,q=a[k]["_per_q"],b[k]["_per_q"]
            for question in questions:
                qid=question["qid"]
                if qid not in p:continue
                key=k+"|paired-v2|"+question["question"]
                h=int.from_bytes(hashlib.sha256(key.encode()).digest()[:4],"big")%3==0
                mm[h].append(q[qid]-p[qid])
            for h in folded:
                totals[h]+=len(mm[h])
                folded[h].append(statistics.mean(mm[h]))
            zeros[k]={"before":sum(x==0 for x in p.values()),"after":sum(x==0 for x in q.values()),"scored":len(q)}
        out["question_split"]={"method":"Stable hash of dataset and question text. Weights fitted on two folds, checked on the third. Public checks also informed feature selection.",
             "tuning_questions":totals[False],"validation_questions":totals[True],
             "tuning_macro_gain":round(statistics.mean(folded[False]),5),"validation_macro_gain":round(statistics.mean(folded[True]),5)}
        out["no_top_ten_hits"]=zeros
out["quick_test"]={"seed":730201,"score":load("20261126-041728-1795637848568295300")["_macro_dev"]["score"],
    "report":"20261126-041728-1795637848568295300/spar.json"}
for name,file in (("protocol","protocol_result"),("edge_cases","deep_edges_result"),("stress","deep_stress_result"),("sampled_resources","deep_resources_result")):
    d=json.loads((root/"logs"/(file+".json")).read_text(encoding="utf8"))
    if "sha256" in d: assert d["sha256"]==out["sha256"]
    out[name]=d
path=root/"results"/"deep_validation.json"
path.write_text(json.dumps(out,indent=2),encoding="utf8")
print(json.dumps([(x["seed"],x["before"],x["after"],x["individual_sets_improved"],x["individual_sets_tied"],x["individual_sets_lower"]) for x in out["full_runs"]]))
print(json.dumps(out["question_split"]))
