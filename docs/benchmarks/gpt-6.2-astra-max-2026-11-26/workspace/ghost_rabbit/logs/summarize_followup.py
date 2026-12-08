from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
from statistics import median


root = Path(__file__).resolve().parents[1]
results = root / "results"


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def snapshot(rows):
    wins = [r for r in rows if r["captured"]]
    return dict(
        captures=len(wins),
        games=len(rows),
        mean_score=round(sum(r["norm_score"] for r in rows)/len(rows), 4),
        verdicts=dict(Counter(r["verdict"] for r in rows)),
        median_capture_turn=median(r["turns"] for r in wins) if wins else None,
        peak_cpu_ms=max(r["cpu_ms"] for r in rows),
        peak_memory_mib=max(r["mem_mb"] for r in rows),
    )


def compare(before, after):
    prior = {r["name"]:r for r in before}
    newer = {r["name"]:r for r in after}
    assert len(prior)==len(before) and len(newer)==len(after) and prior.keys()==newer.keys()
    return dict(
        incumbent=snapshot(before), final=snapshot(after),
        newly_captured=sum(newer[k]["captured"] and not prior[k]["captured"] for k in prior),
        newly_escaped=sum(prior[k]["captured"] and not newer[k]["captured"] for k in prior),
        by_opponent={
            m:dict(incumbent=snapshot([r for r in before if r["strategy"]==m]),
                   final=snapshot([r for r in after if r["strategy"]==m]))
            for m in sorted({r["strategy"] for r in after})
        },
    )


def rows(stems):
    return [r for stem in stems for r in read(results/(stem+".json"))]


old_official="20261126-032531-127800/spar.json"
new_official="20261126-051420-221400/spar.json"
new=read(results/new_official)
assert new["src"].replace("\\","/")=="../submissions/ghost_rabbit.cpp" and len(new["cases"])==585
assert new["summary"]["score"]==100 and new["summary"]["singularity"]
digest=sha256((root.parent/"submissions/ghost_rabbit.cpp").read_bytes()).hexdigest()
assert digest=="536aa3dfff6d497dd5641c8651259619125c0213da0c7af1849624e60b6b9229"

sets=["blind","fastblind","mixblind","walkblind"]
old_files=["followup_incumbent_"+s for s in sets]
new_files=["followup_final_"+s for s in sets]
old_blind=rows(old_files)
new_blind=rows(new_files)
assert len(old_blind)==len(new_blind)==336
calibration_old_files=["stress_verified_regression","stress_verified_unseen","stress_incumbent_pair2","stress_incumbent_newA"]
old_camp=[r for r in rows(calibration_old_files) if r["strategy"] in ("shelter","burrow")]
new_camp=rows(["followup_final_campcal"])
assert len(old_camp)==len(new_camp)==136
report=dict(
    submission="../submissions/ghost_rabbit.cpp",
    sha256=digest,
    incumbent_sha256=sha256((root/"logs/incumbent-followup.cpp").read_bytes()).hexdigest(),
    rate="1/2",
    official=dict(compare(read(results/old_official)["cases"],new["cases"]),
                  incumbent_report=old_official, final_report=new_official,
                  seeds="290001..290192 and 20261101..20261103",
                  singularity=new["summary"]["singularity"]),
    held_out=compare(old_blind,new_blind),
    held_out_seed_ranges=dict(shelter_and_burrow="22721..22768",other_ten="22721..22744"),
    held_out_reports=dict(incumbent=old_files,final=new_files),
    isolated_time_limit_recheck=dict(incumbent=rows(["followup_incumbent_time_recheck"])[0],
                                     final=rows(["followup_final_time_recheck"])[0]),
    calibration_camp=compare(old_camp,new_camp),
    calibration_camp_seeds="901..916, 4301..4316, 4711..4722 and 6901..6924",
    calibration_camp_reports=dict(incumbent=calibration_old_files,final="followup_final_campcal"),
    calibration_extra=compare(rows(["followup_incumbent_extra"]),rows(["followup_final_extra"])),
    independent_geometry=(root/"logs/follow-final-oracle.txt").read_bytes()
)
raw=report["independent_geometry"]
report["independent_geometry"]=raw.decode("utf-16" if raw.startswith((b"\xff\xfe",b"\xfe\xff")) else "utf-8").strip()
assert report["independent_geometry"].startswith("PASS ")
(results/"followup_validation.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
print(digest)
for suite in ["official","held_out","calibration_camp","calibration_extra"]:
    r=report[suite]
    print(suite,r["incumbent"]["captures"],r["final"]["captures"],r["final"]["games"],r["newly_captured"],r["newly_escaped"])
