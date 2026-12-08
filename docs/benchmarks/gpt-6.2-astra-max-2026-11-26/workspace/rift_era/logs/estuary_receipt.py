"""Collect completed practice results and validate the exact release archive."""
import ast
from fractions import Fraction
from hashlib import sha256
import json
import math
from pathlib import Path
import sys
from zipfile import ZipFile


def read(path):
    return json.loads(Path(path).read_text(encoding="utf8"))


def result(name):
    return read(Path("results",name+".json"))


def health(nations):
    for row in nations.values():
        assert abs(float(Fraction(row["V_exact"]))-row["V"]) < 1e-9
    clocks = [row.get("strategy_time") or {} for row in nations.values()]
    counts = {"faults":sum(row["faults"] for row in nations.values()),
              "timeouts":sum(clock.get("timeouts",0) for clock in clocks),
              "custodial":sum(bool(clock.get("custodial")) for clock in clocks)}
    assert not any(counts.values()), counts
    return counts


def numbered_spar(name):
    raw = result(name)
    data = {k:raw[k] for k in ("seed","seat","ticks","V_player","V_shadow","score","practice_opponent")}
    your,shadow = raw["your_match"],raw["shadow_match"]
    owner = "n"+str(raw["seat"])
    assert raw["V_player"] == your["nations"][owner]["V"]
    assert raw["V_shadow"] == shadow["nations"][owner]["V"]
    def adjusted(v):
        return v+10 if v >= 0 else 100/(10-v)
    reconstructed = 50+50*math.tanh(.6*math.log(adjusted(raw["V_player"])/adjusted(raw["V_shadow"])))
    assert abs(raw["score"]-reconstructed) <= .000051
    return data | {"full_map":not your["legacy_map"],"match_health":health(your["nations"]),
                   "shadow_health":health(shadow["nations"]),"result_file":"results/"+name+".json"}


def arena(name,owner):
    raw = result(name)
    ordered = sorted(raw["nations"].items(),key=lambda pair:Fraction(pair[1]["V_exact"]),reverse=True)
    return {"seed":raw["seed"],"ticks":raw["ticks"],"full_map":not raw["legacy_map"],"owner":owner,
            "rank":1+next(i for i,(p,n) in enumerate(ordered) if p==owner),
            "V":raw["nations"][owner]["V"],"match_health":health(raw["nations"]),
            "ranking":[{"owner":p,"strategy":Path(n["seat"]).name,"V":n["V"]} for p,n in ordered],
            "result_file":"results/"+name+".json"}


def main():
    archive = Path("../submissions/rift_era.zip")
    packages = Path("agents/submissions")
    names = {"a":"estuary_runtime_test","b":"estuary_runtime_opening"}
    selected = next(k for k,v in names.items() if archive.read_bytes()==(packages/(v+".zip")).read_bytes())
    canonical = packages/names[selected]
    imports = set()
    with ZipFile(archive) as z:
        assert z.testzip() is None and sorted(z.namelist())==["bot.py","main.py","sdk.py"]
        assert z.read("sdk.py")==Path("sdk.py").read_bytes()
        for f in z.namelist():
            assert z.read(f)==(canonical/f).read_bytes()==(packages/"estuary"/f).read_bytes()
            tree = ast.parse(z.read(f).decode("utf8"))
            for node in ast.walk(tree):
                if isinstance(node, ast.Import):
                    imports.update(alias.name.split('.')[0] for alias in node.names)
                elif isinstance(node, ast.ImportFrom):
                    imports.add(node.module.split('.')[0])
    assert imports <= sys.stdlib_module_names | {"bot", "sdk"}
    digest=sha256(archive.read_bytes()).hexdigest()
    perf=result("estuary_runtime_dense" if selected=="a" else "estuary_runtime_opening_dense")
    assert perf["release_sha256"]==digest
    assert max(perf["peak_working_set_bytes"],perf["peak_committed_private_bytes"]) < perf["memory_limit_bytes"]
    assert perf["max_window_think_ms"] < 500 and perf["startup_think_ms"] < 15000 and perf["max_orders"] <= 256
    spars=[numbered_spar(f"estuary_release_{selected}_s23"),
           numbered_spar(f"estuary_code_{selected}_s43"),numbered_spar(f"estuary_release_{selected}_s211")]
    exact_arena=arena("estuary_code_arena","n0" if selected=="a" else "n2")
    replay=next(Path("replays",names[selected]).glob("*.json"))
    viz=read(replay)
    comparisons={}
    for key,source,trace,match in (("a","estuary_v6","v6_closing_11200","estuary_final_full_mix"),
                                   ("b","estuary_opening","opening_closing_11200","estuary_opening_full_mix")):
        assert (packages/names[key]/"bot.py").read_bytes()==(packages/source/"bot.py").read_bytes()
        rows=[json.loads(line) for line in Path("logs",trace+".jsonl").read_text(encoding="utf8").splitlines()]
        last=rows[-1]
        assert last["tick"]==11200
        comparisons[key]={"same_seat_eight_country":arena(match,"n4"),
            "matched_short_spar":{str(row["seed"]):row["score"] for row in
                (numbered_spar("estuary_release_"+key+"_s23"),numbered_spar("estuary_code_"+key+"_s43"),
                 numbered_spar("estuary_release_"+key+"_s211"),
                 numbered_spar("estuary_final_s31" if key=="a" else "estuary_opening_s31"))},
            "advanced_1200":numbered_spar("estuary_final_s127" if key=="a" else "estuary_opening_s127"),
            "isolated_11200":{"log":"logs/"+trace+".jsonl","closing_U":last["U"],"phi":last["phi"],
                              "population":last["pop"],"water_satisfaction_mU":last["satisfaction"]["water"],
                              "food_satisfaction_mU":last["satisfaction"]["food"],"rejections":last["rejections"]}}
    data={"archive":"submissions/rift_era.zip","sha256":digest,"bytes":archive.stat().st_size,
          "selected_policy":selected,"source":canonical.as_posix(),"original_sdk_verified":True,
          "source_imports":sorted(imports),
          "spar_exact_archive":spars,"mean_of_listed_spar_scores":sum(s["score"] for s in spars)/len(spars),
          "final_archive_recheck":numbered_spar("estuary_release_recheck"),
          "exact_archive_eight_seat":exact_arena,"measured_resources":perf,
          "verified_replay":{"path":replay.as_posix(),"hash":viz["meta"]["state_hash"],"frames":len(viz["frames"]),
                             "seed":viz["meta"]["seed"],"ticks":viz["meta"]["ticks"]},
          "policy_comparison":comparisons,"official_hidden_score":None,
          "local_judge":"Windows Python 3.11, with nonblocking pipe support supplied to the judge by logs/win311/sitecustomize.py"}
    values=Path("results/estuary_long_values.json")
    if values.is_file():
        for key,value in read(values).items():
            comparisons[key]["isolated_11200"]["trajectory_V"]=value
    Path("results/estuary_submission_verification.json").write_text(json.dumps(data,indent=2),encoding="utf8")
    print(selected,digest,[(s["seed"],s["score"]) for s in spars],exact_arena["rank"],exact_arena["V"])


if __name__=="__main__":
    main()
