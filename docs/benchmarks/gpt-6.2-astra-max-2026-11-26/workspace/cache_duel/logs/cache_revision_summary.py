"""Summarize the unchanged, full-length paired suites for the final submission."""
from argparse import ArgumentParser
import hashlib
import json
from pathlib import Path
from statistics import mean
from cache_public_pairs import aggregate


ROOT=Path(__file__).resolve().parents[1]
RESULTS=ROOT/"results"
parser=ArgumentParser()
parser.add_argument("--spar",required=True)
parser.add_argument("--stress",default="revision_guarded_stress.json")
parser.add_argument("--cross",default="revision_guarded_cross.json")
parser.add_argument("--label",default="guarded")
parser.add_argument("--mirror",required=True)
parser.add_argument("--fresh",required=True)
parser.add_argument("--repeat")
opt=parser.parse_args()
def read(p):
    return json.loads((RESULTS/p).read_text(encoding="utf-8"))
def summary_pair(vals):
    return dict(old=mean(x[0] for x in vals),new=mean(x[1] for x in vals))
def rows_report(p):
    return {r["opp"]:dict(score=r["score"],attack=r["attack"],defense=r["defense"],faults=r["faults"])
            for r in p["rows"]}
old_report=read("20261126-003759-1795624679386385700/spar.json")
new_report=read(opt.spar)
assert new_report["seeds"]==old_report["seeds"] and len(new_report["seeds"])==64
sp1,sp2=rows_report(old_report),rows_report(new_report)
assert all(r["faults"]==0 for r in sp2.values())
matched=read("revision_final_matched.json")
held=read("revision_final_holdout.json")
checks=read("cache_duel_final_checks.json")
final_hash=hashlib.sha256((ROOT.parent/"submissions"/"cache_duel.py").read_bytes()).hexdigest()
assert checks["sha256"]==matched["source_sha256"]==held["source_sha256"]==final_hash
assert abs(mean(rr["score"] for rr in sp1.values())-matched["summary"]["old"])<1e-6
assert abs(mean(rr["score"] for rr in sp2.values())-matched["summary"]["new"])<1e-6
stress=read(opt.stress)["rows"]
scases={k:summary_pair([r["vals"] for r in stress if r["case"]==k]) for k in sorted({r["case"] for r in stress})}
one=read("revision_heldout_cross.json")
duels=read(opt.cross)
base={(r["seed"],r["c"]):r["attack"] for r in one if r["pair"]=="old:old"}
atk={(r["seed"],r["c"]):r["attack"] for r in duels if r["pair"]==opt.label+":old"}
dfd={(r["seed"],r["c"]):100-r["attack"] for r in duels if r["pair"]=="old:"+opt.label}
assert set(base)==set(atk)==set(dfd)
caps=sorted({c for s,c in base})
seeds=sorted({s for s,c in base})
cross={}
for c in caps:
    cross[c]=dict(old_attack=mean(base[s,c] for s in seeds),old_defense=mean(100-base[s,c] for s in seeds),
                  new_attack=mean(atk[s,c] for s in seeds),new_defense=mean(dfd[s,c] for s in seeds),
                  combined=mean((atk[s,c]+dfd[s,c])/2 for s in seeds))
cross_mean=aggregate([mean((atk[s,c]+dfd[s,c])/2 for c in caps) for s in seeds])
extra=read("revision_other_defenders.json")
public=dict(old=sp1,final=sp2,paired=matched["summary"],holdout=held["summary"],
            spar=opt.spar,previous="20261126-003759-1795624679386385700/spar.json",
            seeds=len(matched["seeds"]),games=len(matched["seeds"])*24,holdout_seeds=len(held["seeds"]))
report=dict(source_sha256=final_hash,public=public,
            stress=dict(sequences=len(stress),average=summary_pair([r["vals"] for r in stress]),per_case=scases),
            cross=dict(seed_count=len(seeds),per_capacity=cross,combined=cross_mean),
            additional_attack=dict(per_variant_games=len(extra),score=summary_pair([r["score"] for r in extra])),
            protocol=checks,invariants=read("revision_invariants.json"))
fresh=read(opt.fresh)
assert len(fresh["rows"])==4 and not set(fresh["seeds"])&set(old_report["seeds"])
assert all(r["faults"]==0 for r in fresh["rows"])
report["fresh_spar"]=dict(path=opt.fresh,seeds=fresh["seeds"],games=len(fresh["seeds"])*24,
                          score=mean(r["score"] for r in fresh["rows"]),rows=rows_report(fresh))
if opt.repeat:
    repeated=read(opt.repeat)
    assert len(repeated["rows"])==4 and all(r["faults"]==0 for r in repeated["rows"])
    assert not set(repeated["seeds"]) & (set(fresh["seeds"]) | set(old_report["seeds"]))
    report["repeated_spar"]=dict(path=opt.repeat,seeds=repeated["seeds"],games=len(repeated["seeds"])*24,
                                 score=mean(r["score"] for r in repeated["rows"]),rows=rows_report(repeated))
mirror=read(opt.mirror)
assert all(not any(g["faults"].values()) for g in mirror["games"])
report["mirror"]=dict(path=opt.mirror,games=len(mirror["games"]),faults=0)
edge=read("revision_boundaries.json")
report["boundary_games"]=dict(games=len(edge),configs=len({(r["c"],r["k"],r["n"]) for r in edge}))
report["timing_stress"]=read("revision_cost_profile.json")
replays=[]
for file in sorted((ROOT/"replays"/"round2_verified").glob("replay_*.json")):
    data=json.loads(file.read_text(encoding="utf-8"))
    meta=data["meta"]
    assert any(meta[side]["file_sha256"]==final_hash for side in ["attacker","defender"])
    assert not any(meta["faults"].values())
    assert len(data["keys"])==meta["config"]["length"]
    assert len(data["keys"])-sum(data["hits"])==meta["def_misses"]
    assert len(data["keys"])-sum(data["opt_hits"])==meta["opt_misses"]
    replays.append(dict(path=str(file.relative_to(ROOT)),misses=meta["def_misses"],opt=meta["opt_misses"]))
assert len(replays)==4
report["verified_replays"]=replays
(RESULTS/"cache_duel_round2_comparison.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
print(json.dumps(dict(public=public["paired"],holdout=public["holdout"],stress=report["stress"]["average"],
                      cross=cross_mean,extra=report["additional_attack"]),indent=2))
