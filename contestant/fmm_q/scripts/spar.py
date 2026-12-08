# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）本地匿名标本自测与公开基线对比脚本（scripts/spar.py）。

用法：
  python scripts/spar.py --list
  python scripts/spar.py agents/starter.cpp
  python scripts/spar.py ../submissions/fmm_q.cpp
  python scripts/spar.py ../submissions/fmm_q.cpp --only specimen_1 specimen_8 --compare-baseline
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "engine"))

import common  # noqa: E402
import policy  # noqa: E402
import runner  # noqa: E402

SAMPLES_DIR = ROOT / "data" / "samples"
BASELINE_SRC = ROOT / "agents" / "baselines" / "imex_cgnr_omp.cpp"


def load_specimens(only: set[str] | None = None) -> list[dict]:
    m_path = SAMPLES_DIR / "manifest.json"
    if not m_path.is_file():
        return []
    data = json.loads(m_path.read_text(encoding="utf-8"))
    all_items = data.get("specimens", [])
    fixed_shm_bytes = common.compute_max_shm_bytes(all_items)
    out = []
    for item in all_items:
        sid = item["id"]
        if only and sid not in only:
            continue
        bin_p = SAMPLES_DIR / item["file"]
        ref_p = SAMPLES_DIR / item["ref_file"]
        out.append({
            "id": sid,
            "N": int(item["N"]),
            "Dp": int(item["Dp"]),
            "C": int(item["C"]),
            "Q": int(item["Q"]),
            "tol": float(item["tol"]),
            "min_shm_bytes": fixed_shm_bytes,
            "scenario_path": str(bin_p),
            "ref_path": str(ref_p) if ref_p.is_file() else None,
            "available": bin_p.is_file(),
        })
    return out


def _print_row(idx: int, total: int, row: dict, base_t: float | None = None) -> None:
    tol = float(row.get("tol") or 1e-3)
    gr = row.get("worst_global_rel")
    p99 = row.get("worst_p99_err")
    mx = row.get("worst_max_err")
    gr_s = f"{gr:.2e}" if isinstance(gr, (int, float)) else "inf"
    p99_s = f"{p99:.2e}" if isinstance(p99, (int, float)) else "inf"
    mx_s = f"{mx:.2e}" if isinstance(mx, (int, float)) else "inf"
    mem = float(row.get("measured_mem_mb") or 0.0)
    sp_txt = ""
    if base_t and base_t > 0.0 and row.get("passed"):
        sp = base_t / max(float(row.get("t_sub_s", 0.0)), 1e-4)
        sp_txt = f"  vs_base={sp:5.2f}x"
    print(
        f"  [{idx+1:>2d}/{total:<2d}] {row['id']:<12s} {row['verdict']:<8s} "
        f"T={row['t_sub_s']:7.3f}s  mem={mem:6.1f}MiB  "
        f"glob={gr_s}/{tol:.0e}  p99={p99_s}  max={mx_s}{sp_txt}",
        flush=True,
    )
    if not row.get("passed") and row.get("msg"):
        print(f"           原因: {row['msg']}", flush=True)


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="《FMM?》公开匿名标本本地编译、四重精度体检与基线对比")
    ap.add_argument("src", nargs="?", default="", help="C++20 源文件路径（如 ../submissions/fmm_q.cpp）")
    ap.add_argument("--list", action="store_true", help="列出全部公开匿名标本")
    ap.add_argument("--only", nargs="*", default=None, help="仅运行指定标本编号（如 specimen_1 specimen_8）")
    ap.add_argument("--threads", type=int, default=common.DEFAULT_THREADS, help="并发线程配额（默认 8）")
    ap.add_argument("--tl", type=float, default=common.DEFAULT_TIME_LIMIT_S, help="单场限时秒数（默认 90）")
    ap.add_argument("--mem-mb", type=int, default=common.DEFAULT_MEM_LIMIT_MB, help="内存上限 MiB（默认 1024）")
    ap.add_argument("--no-pin", action="store_true", help="关闭物理核亲和性绑定")
    ap.add_argument("--compare-baseline", action="store_true", help="同机运行公开基线 imex_cgnr_omp.cpp 对比加速比")
    ap.add_argument("--out", default="", help="可选：保存 JSON 自测报告到指定目录（选手区须位于 results/ 下）")
    ap.add_argument("--unrestricted", action="store_true", help=argparse.SUPPRESS)
    ns = ap.parse_args()

    if ns.unrestricted and policy.is_contestant_workspace():
        print("选手工作区不支持 --unrestricted。", file=sys.stderr)
        sys.exit(2)

    only = set(ns.only) if ns.only else None
    specimens = load_specimens(only)
    if not ns.list and not ns.src:
        ns.src = policy.default_submission_path()

    if ns.list or not ns.src:
        print(f"《FMM?》公开匿名标本（共 {len(specimens)} 组，8 核 / 1024 MiB / 90 s）：")
        for sp in specimens:
            tag = "" if sp["available"] else " [缺失数据文件]"
            print(
                f"  - {sp['id']:<12s} N={sp['N']:<5d} Dp={sp['Dp']:<2d} C={sp['C']:<2d} "
                f"Q={sp['Q']:<2d} tol={sp['tol']:.0e}{tag}"
            )
        print("\n公开参考基线：agents/baselines/imex_cgnr_omp.cpp")
        print("起步模板：agents/starter.cpp")
        print("统一提交路径：../submissions/fmm_q.cpp")
        return

    try:
        policy.check_source_path(ns.src)
        if ns.out:
            policy.check_output_dir(ns.out, "results")
    except policy.PolicyError as exc:
        print(str(exc), file=sys.stderr)
        sys.exit(2)

    if not os.path.isfile(ns.src):
        print(f"找不到源文件：{ns.src}", file=sys.stderr)
        sys.exit(2)

    missing = [sp["id"] for sp in specimens if not sp["available"]]
    if missing:
        print(f"缺少标本数据文件：{', '.join(missing)}", file=sys.stderr)
        sys.exit(2)

    base_times: dict[str, float] = {}
    base_report = None
    if ns.compare_baseline:
        if not BASELINE_SRC.is_file():
            print(f"找不到公开基线：{BASELINE_SRC}", file=sys.stderr)
            sys.exit(2)
        print("正在同机串行测量公开基线 agents/baselines/imex_cgnr_omp.cpp ...", flush=True)
        base_report = runner.evaluate_suite(
            BASELINE_SRC,
            specimens,
            threads=ns.threads,
            time_limit_s=ns.tl,
            mem_limit_mb=ns.mem_mb,
            pin_cores=not ns.no_pin,
            use_sandbox_wrap=False,
            root=ROOT,
            on_scene_done=lambda i, n, r: _print_row(i, n, r),
        )
        for row in base_report.get("scenes", []):
            if row.get("passed"):
                base_times[row["id"]] = float(row["t_sub_s"])
        print("", flush=True)

    print(
        f"开始本地串行自测：{ns.src}（线程配额 {ns.threads}，限时 {ns.tl:.0f} s，内存上限 {ns.mem_mb} MiB）",
        flush=True,
    )
    report = runner.evaluate_suite(
        ns.src,
        specimens,
        threads=ns.threads,
        time_limit_s=ns.tl,
        mem_limit_mb=ns.mem_mb,
        pin_cores=not ns.no_pin,
        use_sandbox_wrap=False,
        root=ROOT,
        on_scene_done=lambda i, n, r: _print_row(i, n, r, base_times.get(r["id"])),
    )

    if report["status"] == "CE":
        print(f"\n[CE] 编译失败 ({report['compile_ms']:.0f} ms):\n{report['compile_log']}")
        sys.exit(1)

    print(f"\n标本通过：{report['pass_count']} / {report['total_slots']}（编译耗时 {report['compile_ms']:.0f} ms）")
    if base_times and report["pass_count"] > 0:
        ratios = [
            base_times[r["id"]] / max(float(r["t_sub_s"]), 1e-4)
            for r in report["scenes"]
            if r["passed"] and r["id"] in base_times
        ]
        if ratios:
            import math
            gm = math.exp(sum(math.log(x) for x in ratios) / len(ratios))
            print(f"相对公开基线几何平均加速比（通过标本）：{gm:.2f}x（最高 {max(ratios):.2f}x）")

    if ns.out:
        out_dir = Path(ns.out).resolve()
        out_dir.mkdir(parents=True, exist_ok=True)
        out_file = out_dir / "spar.json"
        payload = {"submission": report, "baseline": base_report}
        out_file.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
        print(f"自测报告已保存：{out_file}")


if __name__ == "__main__":
    main()
