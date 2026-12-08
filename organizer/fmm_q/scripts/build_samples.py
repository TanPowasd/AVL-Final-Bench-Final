# -*- coding: utf-8 -*-
"""生成 8 个公开匿名标本（data/samples/specimen_1..8.bin + .ref.bin）并执行 §3.4 全量机制验收。"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
import time

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "engine"))

import common  # noqa: E402
import generator  # noqa: E402

FORMAT_PATH = ROOT / "config" / "format.json"
SAMPLES_DIR = ROOT / "data" / "samples"
REPORT_PATH = ROOT / "results" / "samples_build_report.json"


def build_all_samples(
    *,
    threads: int = common.DEFAULT_THREADS,
    max_attempts: int = 8,
    verify_gates: bool = True,
    only: set[str] | None = None,
) -> dict:
    cfg = json.loads(FORMAT_PATH.read_text(encoding="utf-8"))
    specs = cfg["public_specimens"]
    SAMPLES_DIR.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)

    public_entries: list[dict] = []
    private_entries: list[dict] = []
    t_total0 = time.perf_counter()

    for sp in specs:
        sid = sp["id"]
        if only and sid not in only:
            continue
        regime = sp["regime"]
        bin_path = SAMPLES_DIR / f"{sid}.bin"
        ref_path = SAMPLES_DIR / f"{sid}.ref.bin"

        accepted = False
        rejections: list[dict] = []
        final_res: dict | None = None
        final_seed = int(sp["seed"])

        for attempt in range(max_attempts):
            seed = int(sp["seed"]) + attempt * 1009
            t0 = time.perf_counter()
            try:
                scen, gain_diag = generator.generate_slot(
                    regime=regime,
                    tier=sp.get("tier", "S"),
                    N=int(sp["N"]),
                    Dp=int(sp["Dp"]),
                    C=int(sp["C"]),
                    Q=int(sp["Q"]),
                    tol=float(sp["tol"]),
                    seed=seed,
                    enable_patches=bool(sp.get("enable_patches", False)),
                    num_patches=int(sp.get("num_patches", 2)),
                    patch_indices_override=sp.get("patch_indices"),
                    open_loop=bool(sp.get("open_loop", False)),
                    closed_loop=bool(sp.get("closed_loop", False)),
                    threads=threads,
                    root=ROOT,
                )
                res = generator.solve_and_verify_scenario(
                    scen,
                    bin_path,
                    ref_path,
                    regime=regime,
                    threads=threads,
                    mem_budget_mb=int(cfg["resources"]["oracle_memory_budget_mb"]),
                    verify_gates=verify_gates,
                    root=ROOT,
                )
                gates = res.get("gates")
                ok = True if not verify_gates else bool(gates and gates.get("passed"))
                elapsed = time.perf_counter() - t0
                if ok:
                    accepted = True
                    final_res = res
                    final_seed = seed
                    print(
                        f"  [OK] {sid} ({regime}, N={sp['N']}, C={sp['C']}, Q={sp['Q']}) "
                        f"seed={seed} {elapsed:.2f}s "
                        f"resp_min={gates['min_resp_ratio']:.3f}" if gates else f"  [OK] {sid} {elapsed:.2f}s",
                        flush=True,
                    )
                    if gates:
                        details = []
                        if gates.get("patch_queries", 0) > 0:
                            details.append(f"patch={gates['patch_pass']}/{gates['patch_queries']} (min {gates['min_patch_stale_over_tol']:.2f}x)")
                        if gates.get("open_stretch_queries", 0) > 0:
                            details.append(f"open={gates['open_stretch_pass']}/{gates['open_stretch_queries']} (min {gates['min_open_stale_over_tol']:.2f}x)")
                        if gates.get("closed_queries", 0) > 0:
                            details.append(
                                f"closed(int={gates['closed_interior_pass']},frz={gates['closed_frozen_pass']},"
                                f"once={gates['closed_once_pass']}/{gates['closed_queries']},c_max={gates['max_closed_c']:.3f},"
                                f"once_max={gates['max_once_over_tol']:.2f}x)"
                            )
                        if gates.get("interact_queries", 0) > 0:
                            details.append(f"interact={gates['interact_pass']}/{gates['interact_queries']} (max {gates['max_interact_over_tol']:.2f}x)")
                        if gates.get("has_cancel"):
                            details.append(
                                f"cancel(med={gates['best_cancel_median']:.2f},disp/src={gates['best_disp_to_src']:.3f},"
                                f"int8={gates['best_int8_err_over_tol']:.2f}x)"
                            )
                        if details:
                            print("       " + " | ".join(details), flush=True)
                    private_entries.append({
                        "id": sid,
                        "regime": regime,
                        "seed": final_seed,
                        "attempts": attempt + 1,
                        "rejections": rejections,
                        "gain_diag": gain_diag,
                        **final_res,
                    })
                    break
                else:
                    rejections.append({"seed": seed, "reason": "gates_failed", "gates": gates})
                    summary_g = {k: v for k, v in (gates or {}).items() if k != "queries"}
                    print(f"  [RETRY] {sid} ({regime}) seed={seed} failed gates: {json.dumps(summary_g, ensure_ascii=False)}", flush=True)
            except Exception as exc:
                rejections.append({"seed": seed, "reason": str(exc)})
                print(f"  [RETRY] {sid} ({regime}) seed={seed} error: {exc}", flush=True)

        if not accepted or final_res is None:
            raise RuntimeError(f"Failed to generate qualified specimen {sid} ({regime}) within {max_attempts} attempts")

        # Public manifest entry: STRICTLY ANONYMOUS (no regime, no seed, no internal tags!)
        public_entries.append({
            "id": sid,
            "N": int(sp["N"]),
            "Dp": int(sp["Dp"]),
            "C": int(sp["C"]),
            "Q": int(sp["Q"]),
            "tol": float(sp["tol"]),
            "file": f"{sid}.bin",
            "ref_file": f"{sid}.ref.bin",
            "bin_sha256": final_res["bin_sha256"],
            "ref_sha256": final_res["ref_sha256"],
        })

    if not only:
        manifest = {
            "format": "afb-fmm-q-samples/1",
            "specimens": public_entries,
        }
        (SAMPLES_DIR / "manifest.json").write_text(
            json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
            newline="\n",
        )

    report = {
        "status": "ok",
        "elapsed_s": round(time.perf_counter() - t_total0, 3),
        "specimens": private_entries,
    }
    REPORT_PATH.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
    return report


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="生成《FMM?》8 个公开匿名标本与 FP64 认证真值")
    ap.add_argument("--threads", type=int, default=common.DEFAULT_THREADS)
    ap.add_argument("--max-attempts", type=int, default=8)
    ap.add_argument("--no-verify", action="store_true")
    ap.add_argument("--only", nargs="*", default=None)
    ns = ap.parse_args()
    only = set(ns.only) if ns.only else None
    rep = build_all_samples(threads=ns.threads, max_attempts=ns.max_attempts, verify_gates=not ns.no_verify, only=only)
    print(f"\n公开标本构建完成，总耗时 {rep['elapsed_s']:.2f} s，诊断报告：{REPORT_PATH}")


if __name__ == "__main__":
    main()
