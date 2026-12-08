# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）严格单场景串行评测调度器（scene_jobs=1，防止 L3/内存带宽互抢）。"""
from __future__ import annotations

import json
import os
from pathlib import Path
import statistics
import subprocess
import tempfile
from typing import Any

import common
import metric

PROBLEM_ID = "fmm_q"
TITLE = "FMM?"


def run_single_scene(
    driver_exe: str | Path,
    scenario_path: str | Path,
    *,
    ref_path: str | Path | None = None,
    threads: int = common.DEFAULT_THREADS,
    time_limit_s: float = common.DEFAULT_TIME_LIMIT_S,
    hello_ms: float = common.DEFAULT_HELLO_MS,
    mem_limit_mb: int = common.DEFAULT_MEM_LIMIT_MB,
    pin_cores: bool = True,
    min_shm_bytes: int = 0,
    dump_out_path: str | Path | None = None,
    root: str | Path = common._PROBLEM_ROOT,
) -> dict[str, Any]:
    """调用原生 C++20 host_runner 执行单场严格计时、内存硬限与四重误差判据。"""
    host_exe = common.ensure_host_runner(root)
    shm_dir = str(common.writable_temp_root(root))
    cmd = [
        host_exe,
        "--driver", os.path.abspath(str(driver_exe)),
        "--scenario", os.path.abspath(str(scenario_path)),
        "--shm-dir", shm_dir,
        "--threads", str(int(threads)),
        "--time-limit", f"{float(time_limit_s):.6f}",
        "--hello-ms", f"{float(hello_ms):.3f}",
        "--mem-mb", str(int(mem_limit_mb)),
    ]
    if ref_path is not None and str(ref_path):
        cmd.extend(["--ref", os.path.abspath(str(ref_path))])
    if min_shm_bytes > 0:
        cmd.extend(["--min-shm-bytes", str(int(min_shm_bytes))])
    if dump_out_path is not None:
        cmd.extend(["--dump-out", os.path.abspath(str(dump_out_path))])
    if not pin_cores:
        cmd.append("--no-pin")

    # Watchdog margin over host_runner internal deadline so host_runner always prints structured JSON
    outer_timeout = max(15.0, float(time_limit_s) + 30.0)
    try:
        proc = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=outer_timeout,
        )
    except subprocess.TimeoutExpired:
        return {
            "verdict": "TLE",
            "msg": f"Host runner watchdog expired after {outer_timeout:.1f}s",
            "t_sub_s": float(time_limit_s),
            "measured_mem_mb": 0.0,
            "queries": [],
        }

    raw = (proc.stdout or "").strip()
    if not raw:
        return {
            "verdict": "SYSERR",
            "msg": f"Empty output from host_runner (rc={proc.returncode}): {(proc.stderr or '').strip()}",
            "t_sub_s": 0.0,
            "measured_mem_mb": 0.0,
            "queries": [],
        }
    try:
        # Take the last JSON line in case anything unexpected preceded it
        last_line = raw.splitlines()[-1]
        data = json.loads(last_line)
    except json.JSONDecodeError as exc:
        return {
            "verdict": "SYSERR",
            "msg": f"Malformed host_runner JSON ({exc}): {raw[:300]}",
            "t_sub_s": 0.0,
            "measured_mem_mb": 0.0,
            "queries": [],
        }
    return data


def run_scene_repeated(
    driver_exe: str | Path,
    scenario_path: str | Path,
    *,
    repeats: int = 1,
    ref_path: str | Path | None = None,
    threads: int = common.DEFAULT_THREADS,
    time_limit_s: float = common.DEFAULT_TIME_LIMIT_S,
    hello_ms: float = common.DEFAULT_HELLO_MS,
    mem_limit_mb: int = common.DEFAULT_MEM_LIMIT_MB,
    pin_cores: bool = True,
    min_shm_bytes: int = 0,
    root: str | Path = common._PROBLEM_ROOT,
) -> dict[str, Any]:
    """按 §6.2 协议重复运行同一场景：每轮新进程，须全部通过精度与资源检查，耗时取中位数。"""
    n_rep = max(1, int(repeats))
    runs: list[dict[str, Any]] = []
    for _ in range(n_rep):
        res = run_single_scene(
            driver_exe,
            scenario_path,
            ref_path=ref_path,
            threads=threads,
            time_limit_s=time_limit_s,
            hello_ms=hello_ms,
            mem_limit_mb=mem_limit_mb,
            pin_cores=pin_cores,
            min_shm_bytes=min_shm_bytes,
            root=root,
        )
        runs.append(res)
        if res.get("verdict") not in ("AC", "RUN"):
            res["repeats"] = runs
            return res

    times = [float(r.get("t_sub_s", 0.0)) for r in runs]
    med_t = float(statistics.median(times))
    # Pick representative run closest to median
    rep_idx = min(range(len(runs)), key=lambda i: abs(times[i] - med_t))
    out = dict(runs[rep_idx])
    out["t_sub_s"] = med_t
    out["t_sub_runs_s"] = times
    out["repeats_count"] = n_rep
    out["max_measured_mem_mb"] = max(float(r.get("measured_mem_mb", 0.0)) for r in runs)
    return out


def evaluate_suite(
    src_path: str | Path,
    scenes: list[dict[str, Any]],
    *,
    threads: int = common.DEFAULT_THREADS,
    time_limit_s: float = common.DEFAULT_TIME_LIMIT_S,
    mem_limit_mb: int = common.DEFAULT_MEM_LIMIT_MB,
    pin_cores: bool = True,
    use_sandbox_wrap: bool = True,
    root: str | Path = common._PROBLEM_ROOT,
    on_scene_done: Any = None,
) -> dict[str, Any]:
    """严格串行（scene_jobs=1）编译并评测整套场景，返回完整成绩单字典。"""
    root_p = Path(root).resolve()
    tmp_root = str(common.writable_temp_root(root_p))
    sub_sha = common.digest_file(src_path)

    with tempfile.TemporaryDirectory(prefix="afb_fmmq_run_", dir=tmp_root, ignore_cleanup_errors=True) as build_dir:
        comp = common.compile_submission(src_path, build_dir, root_p, use_sandbox_wrap=use_sandbox_wrap)
        if not comp.ok:
            return {
                "problem": PROBLEM_ID,
                "title": TITLE,
                "src": os.path.abspath(str(src_path)),
                "submission_sha256": sub_sha,
                "status": "CE",
                "compile_ms": round(comp.elapsed_ms, 2),
                "compile_log": comp.log,
                "score": 0.0,
                "pass_count": 0,
                "total_slots": len(scenes),
                "geomean_speedup_passed": 0.0,
                "max_speedup_passed": 0.0,
                "regime_scores": {},
                "scenes": [],
            }

        scene_rows: list[dict[str, Any]] = []
        for idx, sc in enumerate(scenes):
            res = run_scene_repeated(
                comp.exe_path,
                sc["scenario_path"],
                repeats=int(sc.get("repeats", 1)),
                ref_path=sc.get("ref_path"),
                threads=int(sc.get("threads", threads)),
                time_limit_s=float(sc.get("time_limit_s", time_limit_s)),
                mem_limit_mb=int(sc.get("mem_limit_mb", mem_limit_mb)),
                pin_cores=pin_cores,
                min_shm_bytes=int(sc.get("min_shm_bytes", 0)),
                root=root_p,
            )
            passed = (res.get("verdict") == "AC")
            t_sub = float(res.get("t_sub_s", 0.0))
            t_ref = float(sc.get("t_ref_s", 0.0))
            c_k = float(sc.get("c_k", 0.0))
            if t_ref > 0.0 and c_k > 0.0:
                sp, sc_score = metric.scene_score(passed, t_ref, t_sub, c_k)
            else:
                sp, sc_score = (0.0, 0.0)

            row = {
                "index": idx,
                "id": sc.get("id", f"scene_{idx+1}"),
                "regime": sc.get("regime"),
                "tier": sc.get("tier"),
                "verdict": res.get("verdict", "SYSERR"),
                "passed": passed,
                "msg": res.get("msg", ""),
                "N": res.get("N", sc.get("N")),
                "Dp": res.get("Dp", sc.get("Dp")),
                "C": res.get("C", sc.get("C")),
                "Q": res.get("Q", sc.get("Q")),
                "tol": res.get("tol", sc.get("tol")),
                "t_sub_s": round(t_sub, 6),
                "t_ref_s": round(t_ref, 6) if t_ref > 0 else None,
                "c_k": c_k if c_k > 0 else None,
                "speedup": round(sp, 4),
                "score": round(sc_score, 4),
                "hello_ms": res.get("hello_ms"),
                "prepare_ms": res.get("prepare_ms"),
                "measured_mem_mb": res.get("measured_mem_mb"),
                "peak_commit_mb": res.get("peak_commit_mb"),
                "peak_rss_mb": res.get("peak_rss_mb"),
                "page_faults_in_window": res.get("page_faults_in_window"),
                "worst_global_rel": res.get("worst_global_rel"),
                "worst_p99_err": res.get("worst_p99_err"),
                "worst_max_err": res.get("worst_max_err"),
                "queries": res.get("queries", []),
            }
            scene_rows.append(row)
            if on_scene_done is not None:
                on_scene_done(idx, len(scenes), row)

        agg = metric.aggregate_suite_results(scene_rows, total_slots=len(scenes))
        overall = "AC" if agg["pass_count"] == len(scenes) and len(scenes) > 0 else (
            "PC" if agg["pass_count"] > 0 else "FAIL"
        )
        return {
            "problem": PROBLEM_ID,
            "title": TITLE,
            "src": os.path.abspath(str(src_path)),
            "submission_sha256": sub_sha,
            "status": overall,
            "compile_ms": round(comp.elapsed_ms, 2),
            "compile_log": comp.log,
            **agg,
            "scenes": scene_rows,
        }
