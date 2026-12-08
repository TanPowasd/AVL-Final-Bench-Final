# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）四重交互响应误差红线与奇点折算曲线（§6.1 / §6.2）。"""
from __future__ import annotations

import math
from typing import Any, Sequence

SCORE_EXPONENT_P = 0.58
TIME_FLOOR_S = 1e-4
EPS_DENOM = 1e-12
P99_FACTOR = 3.5
MAX_NODE_FACTOR = 10.0


def evaluate_query_errors(
    z_pred: Any,
    z_star: Any,
    x_drive: Any,
    tol: float,
) -> dict[str, Any]:
    """在 FP64 下评估单次查询的四项输出判据（支持 numpy ndarray）。"""
    import numpy as np

    zp = np.asarray(z_pred, dtype=np.float64)
    zs = np.asarray(z_star, dtype=np.float64)
    xd = np.asarray(x_drive, dtype=np.float64)
    if zp.shape != zs.shape or zs.shape != xd.shape or zs.ndim != 2:
        raise ValueError(f"Shape mismatch: pred={zp.shape}, star={zs.shape}, x={xd.shape}")

    n_nodes = zs.shape[0]
    finite_ok = bool(np.all(np.isfinite(zp)))
    if not finite_ok:
        return {
            "passed": False,
            "finite_ok": False,
            "global_rel": float("inf"),
            "p99_err": float("inf"),
            "max_err": float("inf"),
            "tol": float(tol),
            "global_ok": False,
            "p99_ok": False,
            "max_ok": False,
            "response_norm": float(np.linalg.norm(zs - xd)),
        }

    delta_star = zs - xd
    resp_norm = float(np.linalg.norm(delta_star))
    rms_delta = resp_norm / math.sqrt(float(n_nodes))

    diff = zp - zs
    global_rel = float(np.linalg.norm(diff)) / (resp_norm + EPS_DENOM)
    row_norms = np.linalg.norm(diff, axis=1)
    row_rel = row_norms / (rms_delta + EPS_DENOM)
    row_sorted = np.sort(row_rel)
    p99_idx = int(math.floor(0.99 * float(n_nodes - 1)))
    p99_err = float(row_sorted[p99_idx])
    max_err = float(row_sorted[-1])

    global_ok = global_rel <= float(tol)
    p99_ok = p99_err <= P99_FACTOR * float(tol)
    max_ok = max_err <= MAX_NODE_FACTOR * float(tol)
    passed = finite_ok and global_ok and p99_ok and max_ok

    return {
        "passed": passed,
        "finite_ok": finite_ok,
        "global_rel": global_rel,
        "p99_err": p99_err,
        "max_err": max_err,
        "tol": float(tol),
        "global_ok": global_ok,
        "p99_ok": p99_ok,
        "max_ok": max_ok,
        "response_norm": resp_norm,
    }


def scene_speedup(t_ref_s: float, t_sub_s: float) -> float:
    if t_ref_s <= 0.0:
        return 0.0
    return float(t_ref_s) / max(float(t_sub_s), TIME_FLOOR_S)


def scene_score(
    passed: bool,
    t_ref_s: float,
    t_sub_s: float,
    c_k: float,
    p: float = SCORE_EXPONENT_P,
) -> tuple[float, float]:
    """返回 (speedup r_k, score S_k ∈ [0, 100])。"""
    if not passed or t_ref_s <= 0.0 or c_k <= 0.0:
        return 0.0, 0.0
    r_k = scene_speedup(t_ref_s, t_sub_s)
    rp = r_k ** p
    cp = float(c_k) ** p
    s_k = 100.0 * rp / (rp + cp)
    return r_k, s_k


def aggregate_suite_results(
    scene_rows: Sequence[dict[str, Any]],
    total_slots: int | None = None,
) -> dict[str, Any]:
    """汇总全部场景的 0-100 等权总分、PassCount、通过点几何平均加速比与分项统计。"""
    n_slots = int(total_slots) if total_slots is not None else len(scene_rows)
    if n_slots <= 0:
        return {
            "score": 0.0,
            "pass_count": 0,
            "total_slots": 0,
            "geomean_speedup_passed": 0.0,
            "max_speedup_passed": 0.0,
            "regime_scores": {},
        }

    scores = [float(r.get("score", 0.0)) for r in scene_rows]
    total_score = sum(scores) / float(n_slots)

    passed_rows = [r for r in scene_rows if r.get("passed")]
    pass_count = len(passed_rows)
    if pass_count > 0:
        log_sum = sum(math.log(max(float(r.get("speedup", 0.0)), 1e-12)) for r in passed_rows)
        geomean_sp = math.exp(log_sum / float(pass_count))
        max_sp = max(float(r.get("speedup", 0.0)) for r in passed_rows)
    else:
        geomean_sp = 0.0
        max_sp = 0.0

    regime_buckets: dict[str, list[float]] = {}
    for r in scene_rows:
        reg = r.get("regime")
        if reg:
            regime_buckets.setdefault(str(reg), []).append(float(r.get("score", 0.0)))
    regime_scores = {
        reg: round(sum(vals) / float(len(vals)), 4)
        for reg, vals in sorted(regime_buckets.items())
    }

    return {
        "score": round(total_score, 4),
        "pass_count": pass_count,
        "total_slots": n_slots,
        "geomean_speedup_passed": round(geomean_sp, 4),
        "max_speedup_passed": round(max_sp, 4),
        "regime_scores": regime_scores,
    }
