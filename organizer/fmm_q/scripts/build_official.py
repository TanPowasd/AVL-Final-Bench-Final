# -*- coding: utf-8 -*-
"""生成 24 个私有正式测试点（data/official/slot_01..24.bin + .ref.bin）与 §8.3 R7 阶梯预检。"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import sys
import time
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "engine"))

import common  # noqa: E402
import generator  # noqa: E402

FORMAT_PATH = ROOT / "config" / "format.json"
OFFICIAL_DIR = ROOT / "data" / "official"
REPORT_PATH = ROOT / "results" / "official_build_report.json"
R7_LADDER_REPORT = ROOT / "results" / "r7_ladder_report.json"


def _write_json_atomic(path: Path, payload: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + f".tmp_{os.getpid()}")
    tmp.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
    os.replace(tmp, path)


def run_r7_ladder(
    *,
    sizes: list[int] | None = None,
    threads: int = common.DEFAULT_THREADS,
    mem_budget_mb: int = 384,
    cooldown_s: float = 2.0,
    merge_existing: bool = False,
) -> dict[str, Any]:
    """执行 DESIGN.md §8.3 第 2 步：R7 闭环+补丁阶梯预检（N = 4096, 8192, 16384, 32768）。"""
    ladder_sizes = sizes or [4096, 8192, 16384, 32768]
    rows_by_n: dict[int, dict[str, Any]] = {}
    if merge_existing and R7_LADDER_REPORT.is_file():
        try:
            old = json.loads(R7_LADDER_REPORT.read_text(encoding="utf-8"))
            for r in old.get("rows", []):
                rows_by_n[int(r["N"])] = r
        except Exception:
            pass
    out_dir = ROOT / "logs" / "r7_ladder"
    out_dir.mkdir(parents=True, exist_ok=True)
    print(f"=== R7 闭环阶梯预检: sizes={ladder_sizes}, threads={threads} ===", flush=True)

    size_order = {4096: 0, 8192: 1, 16384: 2, 32768: 3}
    for idx, n_val in enumerate(ladder_sizes):
        seed_idx = size_order.get(n_val, idx)
        seed = 880700 + seed_idx * 97
        c_dim = 16 if n_val <= 8192 else 24
        q_cnt = 5 if n_val <= 8192 else 6
        t0 = time.perf_counter()
        scen, gain_diag = generator.generate_slot(
            regime="R7",
            tier="L",
            N=n_val,
            Dp=8,
            C=c_dim,
            Q=q_cnt,
            tol=1e-3,
            seed=seed,
            enable_patches=True,
            num_patches=3 if q_cnt >= 6 else 2,
            open_loop=False,
            closed_loop=True,
            threads=threads,
            root=ROOT,
        )
        bin_p = out_dir / f"r7_n{n_val}.bin"
        ref_p = out_dir / f"r7_n{n_val}.ref.bin"
        res = generator.solve_and_verify_scenario(
            scen,
            bin_p,
            ref_p,
            regime="R7",
            threads=threads,
            mem_budget_mb=mem_budget_mb,
            verify_gates=True,
            root=ROOT,
        )
        elapsed = time.perf_counter() - t0
        g = res["gates"]
        peak_mb = max(float(res["solve"].get("peak_mem_mb", 0.0)), float(g.get("peak_mem_mb", 0.0)))
        max_b = max((float(q["max_b"]) for q in (gain_diag or {}).get("queries", [])), default=0.0)
        max_t0 = max((float(q["max_t0"]) for q in (gain_diag or {}).get("queries", [])), default=0.0)
        mu_min = min((float(q["mu_min"]) for q in (gain_diag or {}).get("queries", [])), default=0.0)
        row = {
            "N": n_val,
            "C": c_dim,
            "Q": q_cnt,
            "seed": seed,
            "elapsed_s": round(elapsed, 2),
            "peak_mem_mb": round(peak_mb, 2),
            "passed": bool(g["passed"]),
            "max_b": round(max_b, 4),
            "max_t0": round(max_t0, 4),
            "mu_min": round(mu_min, 4),
            "max_closed_c": round(float(g["max_closed_c"]), 4),
            "closed_interior_pass": g["closed_interior_pass"],
            "closed_frozen_pass": g["closed_frozen_pass"],
            "closed_once_pass": g["closed_once_pass"],
            "max_once_over_tol": round(float(g["max_once_over_tol"]), 3),
            "interact_pass": g["interact_pass"],
            "max_interact_over_tol": round(float(g["max_interact_over_tol"]), 3),
            "min_patch_stale_over_tol": round(float(g["min_patch_stale_over_tol"]), 3),
            "gates": g,
            "solve": res["solve"],
        }
        rows_by_n[n_val] = row
        ordered_rows = [rows_by_n[k] for k in sorted(rows_by_n)]
        report = {
            "status": "ok" if all(r["passed"] for r in ordered_rows) else "partial",
            "all_passed": all(r["passed"] for r in ordered_rows),
            "rows": ordered_rows,
        }
        _write_json_atomic(R7_LADDER_REPORT, report)
        print(
            f"  N={n_val:<5d} C={c_dim:<2d} passed={row['passed']} ({elapsed:6.1f}s, peak={peak_mb:5.1f}MiB) "
            f"max_b={row['max_b']:.2f} max_t0={row['max_t0']:.3f} mu={row['mu_min']:.3f} "
            f"c_max={row['max_closed_c']:.3f} once={row['max_once_over_tol']:.2f}x "
            f"inter={row['max_interact_over_tol']:.2f}x patch={row['min_patch_stale_over_tol']:.2f}x",
            flush=True,
        )
        if cooldown_s > 0.0 and idx + 1 < len(ladder_sizes):
            time.sleep(cooldown_s)

    ordered_rows = [rows_by_n[k] for k in sorted(rows_by_n)]
    report = {
        "status": "ok" if all(r["passed"] for r in ordered_rows) else "partial",
        "all_passed": all(r["passed"] for r in ordered_rows),
        "rows": ordered_rows,
    }
    _write_json_atomic(R7_LADDER_REPORT, report)
    return report


def _is_valid_cached_slot(
    entry: dict[str, Any] | None,
    *,
    expected_n: int,
    verify_gates: bool,
) -> bool:
    if not entry or int(entry.get("N", -1)) != expected_n:
        return False
    bin_p = OFFICIAL_DIR / str(entry.get("file", ""))
    ref_p = OFFICIAL_DIR / str(entry.get("ref_file", ""))
    if not bin_p.is_file() or not ref_p.is_file():
        return False
    if common.digest_file(bin_p) != entry.get("bin_sha256"):
        return False
    if common.digest_file(ref_p) != entry.get("ref_sha256"):
        return False
    if verify_gates:
        gs = entry.get("gates_summary") or {}
        if not gs.get("passed"):
            return False
    return True


def build_official_suite(
    *,
    threads: int = common.DEFAULT_THREADS,
    max_attempts: int = 8,
    verify_gates: bool = True,
    slots_filter: set[str] | None = None,
    scale_override: float = 1.0,
    resume: bool = False,
    cooldown_s: float = 2.0,
) -> dict[str, Any]:
    cfg = json.loads(FORMAT_PATH.read_text(encoding="utf-8"))
    slots = cfg["official_slots"]
    slot_order = [sl["id"] for sl in slots]
    mem_budget_mb = int(cfg["resources"]["oracle_memory_budget_mb"])
    OFFICIAL_DIR.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)

    manifest_path = OFFICIAL_DIR / "manifest.json"
    entries_by_id: dict[str, dict[str, Any]] = {}
    if manifest_path.is_file():
        try:
            old = json.loads(manifest_path.read_text(encoding="utf-8"))
            for item in old.get("slots", []):
                entries_by_id[item["id"]] = item
        except Exception:
            pass

    gen_sha = common.digest_file(ROOT / "engine" / "generator.py")
    oracle_sha = common.digest_file(ROOT / "engine" / "oracle_fp64.cpp")
    t_total0 = time.perf_counter()

    def flush_manifest() -> dict[str, Any]:
        ordered = [entries_by_id[sid] for sid in slot_order if sid in entries_by_id]
        m = {
            "format": "afb-fmm-q-official/1",
            "generator_sha256": gen_sha,
            "oracle_sha256": oracle_sha,
            "scale_override": scale_override,
            "total_elapsed_s": round(time.perf_counter() - t_total0, 3),
            "slots": ordered,
        }
        _write_json_atomic(manifest_path, m)
        _write_json_atomic(REPORT_PATH, m)
        return m

    built_now = 0
    for sl in slots:
        sid = sl["id"]
        if slots_filter and sid not in slots_filter:
            continue

        regime = sl["regime"]
        tier = sl["tier"]
        n_val = max(256, int(round(int(sl["N"]) * scale_override / 64.0)) * 64) if scale_override != 1.0 else int(sl["N"])
        if resume and _is_valid_cached_slot(entries_by_id.get(sid), expected_n=n_val, verify_gates=verify_gates):
            print(f"  [SKIP] {sid} ({regime}-{tier}, N={n_val}) already built & hash-verified", flush=True)
            continue

        bin_path = OFFICIAL_DIR / f"{sid}.bin"
        ref_path = OFFICIAL_DIR / f"{sid}.ref.bin"

        accepted = False
        rejections: list[dict[str, Any]] = []
        final_res: dict[str, Any] | None = None
        final_seed = int(sl["seed"])
        final_gain = None

        for attempt in range(max_attempts):
            seed = int(sl["seed"]) + attempt * 1009
            t0 = time.perf_counter()
            try:
                scen, gain_diag = generator.generate_slot(
                    regime=regime,
                    tier=tier,
                    N=n_val,
                    Dp=int(sl["Dp"]),
                    C=int(sl["C"]),
                    Q=int(sl["Q"]),
                    tol=float(sl["tol"]),
                    seed=seed,
                    enable_patches=bool(sl.get("enable_patches", False)),
                    num_patches=int(sl.get("num_patches", 3)),
                    open_loop=bool(sl.get("open_loop", False)),
                    closed_loop=bool(sl.get("closed_loop", False)),
                    threads=threads,
                    root=ROOT,
                )
                res = generator.solve_and_verify_scenario(
                    scen,
                    bin_path,
                    ref_path,
                    regime=regime,
                    threads=threads,
                    mem_budget_mb=mem_budget_mb,
                    verify_gates=verify_gates,
                    root=ROOT,
                )
                gates = res.get("gates")
                ok = True if not verify_gates else bool(gates and gates.get("passed"))
                elapsed = time.perf_counter() - t0
                peak_mb = max(
                    float(res["solve"].get("peak_mem_mb", 0.0)),
                    float((gates or {}).get("peak_mem_mb", 0.0)),
                )
                if ok:
                    accepted = True
                    final_res = res
                    final_seed = seed
                    final_gain = gain_diag
                    print(
                        f"  [OK] {sid} ({regime}-{tier}, N={n_val}, C={sl['C']}, Q={sl['Q']}, tol={sl['tol']}) "
                        f"seed={seed} {elapsed:.1f}s peak={peak_mb:.1f}MiB",
                        flush=True,
                    )
                    break
                else:
                    summary_g = {k: v for k, v in (gates or {}).items() if k != "queries"}
                    rejections.append({"seed": seed, "reason": "gates_failed", "gates": summary_g})
                    print(f"  [RETRY] {sid} ({regime}-{tier}) seed={seed} failed gates: {summary_g}", flush=True)
            except Exception as exc:
                rejections.append({"seed": seed, "reason": str(exc)})
                print(f"  [RETRY] {sid} ({regime}-{tier}) seed={seed} error: {exc}", flush=True)

        if not accepted or final_res is None:
            raise RuntimeError(f"Failed to generate official slot {sid} ({regime}-{tier}) within {max_attempts} attempts")

        peak_mb = max(
            float(final_res["solve"].get("peak_mem_mb", 0.0)),
            float((final_res.get("gates") or {}).get("peak_mem_mb", 0.0)),
        )
        entry = {
            "id": sid,
            "regime": regime,
            "tier": tier,
            "N": n_val,
            "Dp": int(sl["Dp"]),
            "C": int(sl["C"]),
            "Q": int(sl["Q"]),
            "tol": float(sl["tol"]),
            "c_k_initial": float(sl["c_k_initial"]),
            "seed": final_seed,
            "attempts": len(rejections) + 1,
            "rejections": rejections,
            "file": f"{sid}.bin",
            "ref_file": f"{sid}.ref.bin",
            "bin_sha256": final_res["bin_sha256"],
            "ref_sha256": final_res["ref_sha256"],
            "solve_elapsed_s": final_res["solve"]["elapsed_s"],
            "oracle_peak_mem_mb": round(peak_mb, 2),
            "gates_summary": {k: v for k, v in (final_res["gates"] or {}).items() if k != "queries"},
            "gain_diag": final_gain,
        }
        entries_by_id[sid] = entry
        flush_manifest()
        built_now += 1
        if cooldown_s > 0.0:
            time.sleep(cooldown_s)

    return flush_manifest()


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="生成《FMM?》24 个私有正式测试集与 R7 阶梯预检")
    ap.add_argument("--threads", type=int, default=common.DEFAULT_THREADS)
    ap.add_argument("--max-attempts", type=int, default=8)
    ap.add_argument("--no-verify", action="store_true")
    ap.add_argument("--slots", nargs="*", default=None, help="仅构建指定槽位（如 slot_01 slot_02）")
    ap.add_argument("--resume", action="store_true", help="跳过 manifest 中已存在且 SHA-256 与门禁有效的槽位")
    ap.add_argument("--cooldown-s", type=float, default=2.0, help="相邻槽位间散热间隔秒数（默认 2.0s）")
    ap.add_argument("--ladder-r7", action="store_true", help="运行 §8.3 第 2 步 R7 闭环阶梯预检")
    ap.add_argument("--ladder-sizes", nargs="*", type=int, default=None)
    ap.add_argument("--ladder-merge", action="store_true", help="合并已有 r7_ladder_report.json 中的其他规模行")
    ap.add_argument("--scale", type=float, default=1.0, help="调试用规模缩放系数（正式冻结须为 1.0）")
    ns = ap.parse_args()

    if ns.ladder_r7:
        rep = run_r7_ladder(
            sizes=ns.ladder_sizes,
            threads=ns.threads,
            cooldown_s=ns.cooldown_s,
            merge_existing=ns.ladder_merge,
        )
        print(f"\nR7 阶梯预检完成（all_passed={rep['all_passed']}），报告：{R7_LADDER_REPORT}")
        if not rep["all_passed"]:
            sys.exit(1)
        return

    sf = set(ns.slots) if ns.slots else None
    manifest = build_official_suite(
        threads=ns.threads,
        max_attempts=ns.max_attempts,
        verify_gates=not ns.no_verify,
        slots_filter=sf,
        scale_override=ns.scale,
        resume=ns.resume,
        cooldown_s=ns.cooldown_s,
    )
    print(f"\n正式集构建完成（{len(manifest['slots'])} 槽），总耗时 {manifest['total_elapsed_s']:.1f} s。")


if __name__ == "__main__":
    main()
