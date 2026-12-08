"""Update the held-out paired results for the last, defense-only revision."""
import argparse, ast, hashlib
from cache_public_pairs import *

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("group",choices=["holdout","matched"])
    args=ap.parse_args()
    src=ROOT/"results"/("revision_public_"+args.group+".json")
    data=json.loads(src.read_text())
    stage=ROOT/"agents"/"submissions"/"cache_intermediate_r2.py"
    final=ROOT/"agents"/"submissions"/"cache_verified_r2_candidate.py"
    assert hashlib.sha256(stage.read_bytes()).hexdigest()==data["source_sha256"]
    def attack_tree(path):
        tree=ast.parse(path.read_bytes())
        parts=[]
        for node in tree.body:
            parts.append(ast.dump(node,include_attributes=False))
            if getattr(node,"name","")=="Attacker":
                break
        return parts
    assert attack_tree(stage)==attack_tree(final)
    current,prev=module("guarded"),module("old")
    changes=0
    for row in data["rows"]:
        cfg=next(c for c in CONFIGS if c[0]==row["c"])
        tr=list(sequence(row["case"],cfg,row["seed"],prev))
        newval=100*belady_misses(tr,cfg[0])/defense(current.Defender,tr,cfg,row["seed"])
        changes+=newval!=row["defense"][1]
        row["defense"][1]=newval
    data.update(summary=summarize(data["rows"]),changed_defense_games=changes,
                source_sha256=hashlib.sha256(final.read_bytes()).hexdigest())
    (ROOT/"results"/("revision_final_"+args.group+".json")).write_text(json.dumps(data))
    print(changes,data["summary"],flush=True)
