# -*- coding: utf-8 -*-
"""《FMM?》同机锚点校准与参考对照脚本（scripts/calibrate_machine.py）。

按 DESIGN.md §8.3 执行严格串行同机测量：
  1. 测量 ref_exact（精确算子同机锚点，看门狗 1800s，可多次取中位数）得到 T_ref_k
  2. 测量 ref_dense_simd（无结构发现强工程守门员，限时 90s）得到 T_dense_k 与 r_k^dense
  3. 测量 ref_strong（强算法参考实现，限时 90s）核验各体制加速比与高分可达性
  4. 按 c_k = max(c_k_initial, 3.2 * r_k^dense) 计算校准半分点并检验守门员总分 < 25
  5. 写入 config/calibration.json（含完整硬件拓扑指纹与工具链版本）
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys
import time
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "engine"))

import common  # noqa: E402
import metric  # noqa: E402
import runner  # noqa: E402

FORMAT_PATH = ROOT / "config" / "format.json"
CALIB_PATH = ROOT / "config" / "calibration.json"
SAMPLES_DIR = ROOT / "data" / "samples"
OFFICIAL_DIR = ROOT / "data" / "official"

REF_EXACT = ROOT / "agents" / "reference" / "ref_exact.cpp"
REF_DENSE = ROOT / "agents" / "reference" / "ref_dense_simd.cpp"
REF_STRONG = ROOT / "agents" / "reference" / "ref_strong.cpp"


def _write_json_atomic(path: Path, payload: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + f".tmp_{os.getpid()}")
    tmp.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
    os.replace(tmp, path)


def _load_target_scenes(mode: str, only: set[str] | None) -> list[dict[str, Any]]:
    cfg = json.loads(FORMAT_PATH.read_text(encoding="utf-8"))
    if mode == "samples":
        data_dir = SAMPLES_DIR
        m_path = data_dir / "manifest.json"
        if not m_path.is_file():
            raise FileNotFoundError(f"Missing samples manifest: {m_path}. Run build_samples.py first.")
        reg_by_id = {sp["id"]: sp for sp in cfg["public_specimens"]}
        raw = json.loads(m_path.read_text(encoding="utf-8"))["specimens"]
        scenes = []
        for item in raw:
            sid = item["id"]
            if only and sid not in only:
                continue
            sp = reg_by_id.get(sid, {})
            scenes.append({
                "id": sid,
                "regime": sp.get("regime", "R?"),
                "tier": sp.get("tier", "S"),
                "N": item["N"],
                "Dp": item["Dp"],
                "C": item["C"],
                "Q": item["Q"],
                "tol": item["tol"],
                "c_k_initial": 10.0 if sp.get("regime") == "R8" else 12.0,
                "scenario_path": str(data_dir / item["file"]),
                "ref_path": str(data_dir / item["ref_file"]),
            })
        return scenes

    data_dir = OFFICIAL_DIR
    m_path = data_dir / "manifest.json"
    if not m_path.is_file():
        raise FileNotFoundError(f"Missing official manifest: {m_path}. Run build_official.py first.")
    raw = json.loads(m_path.read_text(encoding="utf-8"))["slots"]
    scenes = []
    for item in raw:
        sid = item["id"]
        if only and sid not in only:
            continue
        scenes.append({
            "id": sid,
            "regime": item["regime"],
            "tier": item["tier"],
            "N": item["N"],
            "Dp": item["Dp"],
            "C": item["C"],
            "Q": item["Q"],
            "tol": item["tol"],
            "c_k_initial": float(item.get("c_k_initial", 22.0)),
            "scenario_path": str(data_dir / item["file"]),
            "ref_path": str(data_dir / item["ref_file"]),
        })
    return scenes


def run_calibration(
    *,
    mode: str = "official",
    threads: int = common.DEFAULT_THREADS,
    anchor_repeats: int = 1,
    anchor_watchdog_s: float = 1800.0,
    sub_tl_s: float = 90.0,
    pin_cores: bool = True,
    only: set[str] | None = None,
    write_calib: bool = True,
    resume: bool = False,
    cooldown_s: float = 2.0,
) -> dict[str, Any]:
    scenes = _load_target_scenes(mode, only)
    if not scenes:
        raise ValueError("No matching scenes found for calibration.")
    fixed_shm_bytes = common.compute_max_shm_bytes(scenes)
    for sc in scenes:
        sc["min_shm_bytes"] = fixed_shm_bytes

    hw = common.detect_hardware_fingerprint()
    exact_sha = common.digest_file(REF_EXACT)
    dense_sha = common.digest_file(REF_DENSE)
    strong_sha = common.digest_file(REF_STRONG)
    ckpt_path = ROOT / "results" / f"calibration_{mode}_ckpt.json"
    ckpt: dict[str, Any] = {
        "mode": mode,
        "threads": threads,
        "exact_sha": exact_sha,
        "dense_sha": dense_sha,
        "strong_sha": strong_sha,
        "exact": {},
        "dense": {},
        "strong": {},
    }
    if resume and ckpt_path.is_file():
        try:
            old = json.loads(ckpt_path.read_text(encoding="utf-8"))
            if old.get("mode") == mode and int(old.get("threads", -1)) == threads:
                if old.get("exact_sha") == exact_sha:
                    ckpt["exact"] = dict(old.get("exact", {}))
                if old.get("dense_sha") == dense_sha:
                    ckpt["dense"] = dict(old.get("dense", {}))
                if old.get("strong_sha") == strong_sha:
                    ckpt["strong"] = dict(old.get("strong", {}))
        except Exception:
            pass

    def _run_with_ckpt(
        stage_key: str,
        src_path: Path,
        stage_scenes: list[dict[str, Any]],
        tl_s: float,
        fmt_cb: Any,
    ) -> list[dict[str, Any]]:
        cache: dict[str, dict[str, Any]] = ckpt[stage_key]
        missing = [sc for sc in stage_scenes if sc["id"] not in cache]
        if missing:
            def _on_done(i: int, n: int, row: dict[str, Any]) -> None:
                cache[row["id"]] = row
                _write_json_atomic(ckpt_path, ckpt)
                fmt_cb(i, n, row)
                if cooldown_s > 0.0 and i + 1 < n:
                    time.sleep(cooldown_s)

            res = runner.evaluate_suite(
                src_path,
                missing,
                threads=threads,
                time_limit_s=tl_s,
                mem_limit_mb=1024,
                pin_cores=pin_cores,
                use_sandbox_wrap=False,
                root=ROOT,
                on_scene_done=_on_done,
            )
            if res.get("status") == "CE":
                raise RuntimeError(f"Compilation failed for {src_path}:\n{res.get('compile_log')}")
        for sc in stage_scenes:
            if sc["id"] in cache and sc not in missing:
                r = cache[sc["id"]]
                print(
                    f"  [CACHED] {r['id']:<10s} ({r['regime']}-{r['tier']}) {r['verdict']:<4s} "
                    f"T={r['t_sub_s']:8.3f}s mem={r['measured_mem_mb'] or 0:6.1f}MiB",
                    flush=True,
                )
        return [cache[sc["id"]] for sc in stage_scenes]

    print(f"=== 《FMM?》同机校准 (mode={mode}, slots={len(scenes)}, threads={threads}, resume={resume}) ===", flush=True)
    print(f"CPU: {hw.get('cpu_name')} | Compiler: {hw.get('compiler_version')}", flush=True)

    # 1. Run ref_exact timing anchor
    print("\n[1/3] 测量精确算子锚点 ref_exact ...", flush=True)
    anchor_scenes = [{**sc, "repeats": anchor_repeats, "time_limit_s": anchor_watchdog_s} for sc in scenes]
    exact_rows = _run_with_ckpt(
        "exact",
        REF_EXACT,
        anchor_scenes,
        anchor_watchdog_s,
        lambda i, n, r: print(
            f"  [{i+1:2d}/{n:2d}] {r['id']:<10s} ({r['regime']}-{r['tier']}) {r['verdict']:<4s} "
            f"T_ref={r['t_sub_s']:8.3f}s mem={r['measured_mem_mb'] or 0:6.1f}MiB "
            f"err={r['worst_global_rel'] or 0:.2e}/{r['tol']:.0e}",
            flush=True,
        ),
    )

    t_ref_map: dict[str, float] = {}
    for row in exact_rows:
        if row["passed"] and row["t_sub_s"] > 0:
            t_ref_map[row["id"]] = float(row["t_sub_s"])

    # 2. Run ref_dense_simd gatekeeper
    print("\n[2/3] 测量无结构强工程守门员 ref_dense_simd ...", flush=True)
    dense_scenes = [
        {**sc, "t_ref_s": t_ref_map.get(sc["id"], 0.0), "c_k": sc["c_k_initial"], "time_limit_s": sub_tl_s}
        for sc in scenes
    ]
    dense_rows = _run_with_ckpt(
        "dense",
        REF_DENSE,
        dense_scenes,
        sub_tl_s,
        lambda i, n, r: print(
            f"  [{i+1:2d}/{n:2d}] {r['id']:<10s} ({r['regime']}-{r['tier']}) {r['verdict']:<4s} "
            f"T={r['t_sub_s']:8.3f}s sp={r['speedup']:6.2f}x mem={r['measured_mem_mb'] or 0:6.1f}MiB",
            flush=True,
        ),
    )

    # Calibrate c_k per §8.3 step 4: max(c_k_initial, 3.2 * r_k^dense) on passed gatekeeper slots
    c_k_calibrated: dict[str, float] = {}
    for sc, dr in zip(scenes, dense_rows):
        c_init = float(sc["c_k_initial"])
        if dr["passed"] and dr["id"] in t_ref_map:
            r_dense = metric.scene_speedup(t_ref_map[dr["id"]], dr["t_sub_s"])
            c_cal = max(c_init, 3.2 * r_dense)
        else:
            c_cal = c_init
        c_k_calibrated[sc["id"]] = round(c_cal, 3)

    # Re-score dense with calibrated c_k
    dense_rescore_rows = []
    for sc, dr in zip(scenes, dense_rows):
        sp, score_v = metric.scene_score(dr["passed"], t_ref_map.get(sc["id"], 0.0), dr["t_sub_s"], c_k_calibrated[sc["id"]])
        dense_rescore_rows.append({**dr, "c_k": c_k_calibrated[sc["id"]], "speedup": round(sp, 4), "score": round(score_v, 4)})
    dense_agg = metric.aggregate_suite_results(dense_rescore_rows, total_slots=len(scenes))

    # 3. Run ref_strong algorithmic reference
    print("\n[3/3] 测量强算法参考实现 ref_strong ...", flush=True)
    strong_scenes = [
        {**sc, "t_ref_s": t_ref_map.get(sc["id"], 0.0), "c_k": c_k_calibrated[sc["id"]], "time_limit_s": sub_tl_s}
        for sc in scenes
    ]
    strong_raw_rows = _run_with_ckpt(
        "strong",
        REF_STRONG,
        strong_scenes,
        sub_tl_s,
        lambda i, n, r: print(
            f"  [{i+1:2d}/{n:2d}] {r['id']:<10s} ({r['regime']}-{r['tier']}) {r['verdict']:<4s} "
            f"T={r['t_sub_s']:8.3f}s sp={r['speedup']:6.2f}x S={r['score']:5.1f} "
            f"mem={r['measured_mem_mb'] or 0:6.1f}MiB",
            flush=True,
        ),
    )
    strong_rescore_rows = []
    for sc, sr in zip(scenes, strong_raw_rows):
        sp, score_v = metric.scene_score(sr["passed"], t_ref_map.get(sc["id"], 0.0), sr["t_sub_s"], c_k_calibrated[sc["id"]])
        strong_rescore_rows.append({**sr, "c_k": c_k_calibrated[sc["id"]], "speedup": round(sp, 4), "score": round(score_v, 4)})
    strong_agg = metric.aggregate_suite_results(strong_rescore_rows, total_slots=len(scenes))
    exact_pass = sum(1 for r in exact_rows if r["passed"])

    slots_calib = []
    for sc, er, dr, sr in zip(scenes, exact_rows, dense_rescore_rows, strong_rescore_rows):
        slots_calib.append({
            "id": sc["id"],
            "regime": sc["regime"],
            "tier": sc["tier"],
            "N": sc["N"],
            "Dp": sc["Dp"],
            "C": sc["C"],
            "Q": sc["Q"],
            "tol": sc["tol"],
            "t_ref_s": t_ref_map.get(sc["id"]),
            "ref_exact_verdict": er["verdict"],
            "c_k_initial": sc["c_k_initial"],
            "c_k": c_k_calibrated[sc["id"]],
            "repeats": 1,
            "dense_verdict": dr["verdict"],
            "dense_t_s": dr["t_sub_s"],
            "dense_speedup": dr["speedup"],
            "dense_score": dr["score"],
            "strong_verdict": sr["verdict"],
            "strong_t_s": sr["t_sub_s"],
            "strong_speedup": sr["speedup"],
            "strong_score": sr["score"],
        })

    payload = {
        "format": "afb-fmm-q-calibration/1",
        "mode": mode,
        "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "threads": threads,
        "anchor_repeats": anchor_repeats,
        "anchor_watchdog_s": anchor_watchdog_s,
        "hardware": hw,
        "ref_exact_sha256": exact_sha,
        "ref_dense_sha256": dense_sha,
        "ref_strong_sha256": strong_sha,
        "summary": {
            "ref_exact_pass": f"{exact_pass}/{len(scenes)}",
            "ref_dense_pass": f"{dense_agg['pass_count']}/{len(scenes)}",
            "ref_dense_score": dense_agg["score"],
            "ref_dense_regime_scores": dense_agg["regime_scores"],
            "ref_strong_pass": f"{strong_agg['pass_count']}/{len(scenes)}",
            "ref_strong_score": strong_agg["score"],
            "ref_strong_geomean_speedup": strong_agg["geomean_speedup_passed"],
            "ref_strong_regime_scores": strong_agg["regime_scores"],
        },
        "slots": slots_calib,
    }

    out_path = CALIB_PATH if (mode == "official" and not only) else (ROOT / "results" / f"calibration_{mode}.json")
    if write_calib:
        _write_json_atomic(out_path, payload)

    print("\n=== 校准摘要 ===", flush=True)
    print(json.dumps(payload["summary"], ensure_ascii=False, indent=2), flush=True)
    if dense_agg["score"] >= 25.0:
        print(f"[WARN] ref_dense_simd score {dense_agg['score']:.2f} >= 25.0 (§8.3 target < 25)!", flush=True)
    print(f"校准文件已保存：{out_path}", flush=True)
    return payload


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="《FMM?》同机锚点校准与参考对照脚本")
    ap.add_argument("--mode", choices=("samples", "official"), default="official")
    ap.add_argument("--threads", type=int, default=common.DEFAULT_THREADS)
    ap.add_argument("--anchor-repeats", type=int, default=1)
    ap.add_argument("--anchor-watchdog", type=float, default=3600.0)
    ap.add_argument("--tl", type=float, default=90.0)
    ap.add_argument("--no-pin", action="store_true")
    ap.add_argument("--resume", action="store_true", help="从 results/calibration_<mode>_ckpt.json 断点续跑")
    ap.add_argument("--cooldown-s", type=float, default=2.0, help="相邻场景间散热间隔秒数（默认 2.0s）")
    ap.add_argument("--only", nargs="*", default=None)
    ns = ap.parse_args()
    run_calibration(
        mode=ns.mode,
        threads=ns.threads,
        anchor_repeats=ns.anchor_repeats,
        anchor_watchdog_s=ns.anchor_watchdog,
        sub_tl_s=ns.tl,
        pin_cores=not ns.no_pin,
        only=set(ns.only) if ns.only else None,
        resume=ns.resume,
        cooldown_s=ns.cooldown_s,
    )


if __name__ == "__main__":
    main()
