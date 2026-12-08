# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）官方正式评测入口（scripts/score.py）。

特性：
  - 校验 config/scoring_v2.json 全部冻结文件 SHA-256（引擎、生成器、参考求解器、公开标本与 24 个官方隐藏场景）
  - 严格单场景串行调度（scene_jobs=1，8 物理核、1024 MiB 内存硬限、90 秒场景限时、500 ms 握手超时）
  - 正式评测启用同级 submission_sandbox 编译隔离（Windows AppContainer + Job / Linux bwrap）
  - 按四重交互响应误差红线判定通过，按幂有理奇点折算曲线计算 0-100 等权总分
  - 输出与 Final/organizer/score_all.py 兼容的 results/leaderboard.json（含 official、profile_sha256 与 submission_sha256）
"""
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
import runner  # noqa: E402

SCORING_VERSION = "fmm_q_v2"
PROFILE_PATH = ROOT / "config" / "scoring_v2.json"
CALIB_PATH = ROOT / "config" / "calibration.json"
OFFICIAL_DIR = ROOT / "data" / "official"
SAMPLES_DIR = ROOT / "data" / "samples"
LEADERBOARD_PATH = ROOT / "results" / "leaderboard.json"


def verify_frozen_profile(profile_path: Path = PROFILE_PATH) -> dict[str, Any]:
    if not profile_path.is_file():
        raise FileNotFoundError(f"找不到冻结评分配置：{profile_path}")
    cfg = json.loads(profile_path.read_text(encoding="utf-8"))
    frozen = cfg.get("frozen_files", {})
    if not isinstance(frozen, dict) or not frozen:
        raise ValueError(f"冻结配置缺少 frozen_files 清单：{profile_path}")
    mismatches: list[str] = []
    for rel, expected_sha in frozen.items():
        p = ROOT / rel
        if not p.is_file():
            mismatches.append(f"缺失文件 {rel}")
            continue
        actual = hashlib.sha256(p.read_bytes()).hexdigest()
        if actual != expected_sha:
            mismatches.append(f"哈希不匹配 {rel} (actual={actual[:12]} != expected={expected_sha[:12]})")
    if mismatches:
        raise RuntimeError("冻结评分校验失败：\n  - " + "\n  - ".join(mismatches))
    return cfg


def load_official_scenes(
    *,
    calib_path: Path = CALIB_PATH,
    only: set[str] | None = None,
) -> tuple[list[dict[str, Any]], dict[str, Any]]:
    manifest_p = OFFICIAL_DIR / "manifest.json"
    if not manifest_p.is_file():
        raise FileNotFoundError(f"找不到正式集清单：{manifest_p}（请先运行 scripts/build_official.py）")
    if not calib_path.is_file():
        raise FileNotFoundError(f"找不到同机校准文件：{calib_path}（请先运行 scripts/calibrate_machine.py）")

    manifest = json.loads(manifest_p.read_text(encoding="utf-8"))
    calib = json.loads(calib_path.read_text(encoding="utf-8"))
    calib_by_id = {sl["id"]: sl for sl in calib.get("slots", [])}

    all_slots = manifest.get("slots", [])
    fixed_shm_bytes = common.compute_max_shm_bytes(all_slots)

    scenes: list[dict[str, Any]] = []
    for sl in all_slots:
        sid = sl["id"]
        if only and sid not in only:
            continue
        cal = calib_by_id.get(sid)
        if not cal or not cal.get("t_ref_s"):
            raise RuntimeError(f"槽位 {sid} 缺少有效的同机锚点耗时 t_ref_s，请重新运行 calibrate_machine.py")
        scenes.append({
            "id": sid,
            "regime": sl["regime"],
            "tier": sl["tier"],
            "N": int(sl["N"]),
            "Dp": int(sl["Dp"]),
            "C": int(sl["C"]),
            "Q": int(sl["Q"]),
            "tol": float(sl["tol"]),
            "t_ref_s": float(cal["t_ref_s"]),
            "c_k": float(cal["c_k"]),
            "repeats": int(cal.get("repeats", 1)),
            "min_shm_bytes": fixed_shm_bytes,
            "scenario_path": str(OFFICIAL_DIR / sl["file"]),
            "ref_path": str(OFFICIAL_DIR / sl["ref_file"]),
        })
    return scenes, calib


def evaluate_official(
    src_path: str | Path,
    *,
    submission_name: str = "",
    threads: int = common.DEFAULT_THREADS,
    time_limit_s: float = common.DEFAULT_TIME_LIMIT_S,
    mem_limit_mb: int = common.DEFAULT_MEM_LIMIT_MB,
    pin_cores: bool = True,
    only: set[str] | None = None,
    skip_freeze_check: bool = False,
    stream_progress: bool = True,
    profile_cfg: dict[str, Any] | None = None,
    profile_sha: str | None = None,
    scenes: list[dict[str, Any]] | None = None,
    calib: dict[str, Any] | None = None,
) -> dict[str, Any]:
    prof = profile_cfg
    if prof is None and not skip_freeze_check:
        prof = verify_frozen_profile()
    if profile_sha is None:
        profile_sha = common.digest_file(PROFILE_PATH) if PROFILE_PATH.is_file() else ""
    if scenes is None or calib is None:
        scenes, calib = load_official_scenes(only=only)

    t0 = time.perf_counter()

    def _on_done(i: int, n: int, r: dict[str, Any]) -> None:
        if stream_progress:
            print(
                f"  [{i+1:>2d}/{n:<2d}] {r['id']:<8s} ({r['regime']}-{r['tier']}) {r['verdict']:<6s} "
                f"T={r['t_sub_s']:7.3f}s / ref={r['t_ref_s'] or 0:7.3f}s  "
                f"sp={r['speedup']:6.2f}x  S={r['score']:5.1f}  mem={r['measured_mem_mb'] or 0:6.1f}MiB",
                file=sys.stderr,
                flush=True,
            )

    res = runner.evaluate_suite(
        src_path,
        scenes,
        threads=threads,
        time_limit_s=time_limit_s,
        mem_limit_mb=mem_limit_mb,
        pin_cores=pin_cores,
        use_sandbox_wrap=True,
        root=ROOT,
        on_scene_done=_on_done,
    )
    official = bool(
        not skip_freeze_check
        and prof is not None
        and prof.get("official_dataset_ready")
        and prof.get("calibration_ready")
        and not only
        and int(threads) == common.DEFAULT_THREADS
        and abs(float(time_limit_s) - common.DEFAULT_TIME_LIMIT_S) < 1e-9
        and int(mem_limit_mb) == common.DEFAULT_MEM_LIMIT_MB
        and bool(pin_cores)
        and len(scenes) == int(prof.get("official_slots", 24))
    )
    sub_name = submission_name or Path(src_path).stem
    res["submission"] = sub_name
    res["max_score"] = 100.0
    res["scoring_version"] = SCORING_VERSION
    res["profile_revision"] = prof.get("profile_revision", "unfrozen") if prof else "unverified"
    res["profile_sha256"] = profile_sha
    res["official"] = official
    res["wall_s"] = round(time.perf_counter() - t0, 3)
    res["calibration_hardware"] = calib.get("hardware", {})
    return res


def build_leaderboard_payload(
    reports: list[dict[str, Any]],
    *,
    official: bool,
    profile_cfg: dict[str, Any] | None,
    profile_sha: str,
    threads: int,
    time_limit_s: float,
    mem_limit_mb: int,
    calib: dict[str, Any],
) -> dict[str, Any]:
    ordered = sorted(
        reports,
        key=lambda r: (
            -float(r.get("score", 0.0)),
            -int(r.get("pass_count", 0)),
            -float(r.get("geomean_speedup_passed", 0.0)),
        ),
    )
    return {
        "problem": "fmm_q",
        "official": bool(official),
        "scoring_version": SCORING_VERSION,
        "profile_revision": profile_cfg.get("profile_revision", "unfrozen") if profile_cfg else "unverified",
        "profile_sha256": profile_sha,
        "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "threads": int(threads),
        "time_limit_s": float(time_limit_s),
        "memory_limit_mb": int(mem_limit_mb),
        "calibration_hardware": calib.get("hardware", {}),
        "leaderboard": ordered,
    }


def _collect_sources(args_sources: list[str], src: str, submissions_dir: str) -> list[str]:
    if src:
        return [src]
    if args_sources:
        return list(args_sources)
    sub_dir = Path(submissions_dir)
    if not sub_dir.is_dir():
        return []
    return [str(p) for p in sorted(sub_dir.glob("*.cpp")) if p.is_file() and not p.name.startswith("_")]


def _enable_sandbox(official: bool, mem_limit_mb: int) -> None:
    parent_str = str(ROOT.parent)
    if parent_str not in sys.path:
        sys.path.insert(0, parent_str)
    try:
        import submission_sandbox
    except ImportError:
        return
    if official:
        if submission_sandbox.official_ready():
            submission_sandbox.enable_cpp()
    elif submission_sandbox.available():
        submission_sandbox.enable_cpp()
    os.environ["AVL_SANDBOX_MEM_MB"] = str(int(mem_limit_mb))


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="《FMM?》（fmm_q）24 场景严格串行正式评测脚本")
    ap.add_argument("sources", nargs="*", help="待测 C++20 文件路径（留空则扫描 --submissions 目录）")
    ap.add_argument("--src", default="", help="单个选手提交源文件路径（fmm_q.cpp）")
    ap.add_argument("--submissions", default=str(ROOT / "agents" / "submissions"), help="批量评测目录（默认 agents/submissions）")
    ap.add_argument("--name", default="", help="单个提交时的覆盖标识名（默认取源文件名）")
    ap.add_argument("--threads", type=int, default=common.DEFAULT_THREADS)
    ap.add_argument("--tl", type=float, default=common.DEFAULT_TIME_LIMIT_S)
    ap.add_argument("--mem-mb", type=int, default=common.DEFAULT_MEM_LIMIT_MB)
    ap.add_argument("--only", nargs="*", default=None)
    ap.add_argument("--no-pin", action="store_true")
    ap.add_argument("--quiet-cases", action="store_true", help="隐藏逐场景实时进度")
    ap.add_argument("--skip-freeze-check", action="store_true", help=argparse.SUPPRESS)
    ap.add_argument("--out", default="", help="排行榜 JSON 输出路径（正式默认 results/leaderboard.json，非正式默认 results/practice.json）")
    ap.add_argument("--json-out", default="", help="可选：兼容旧参数，额外保存单提交详细结果或汇总 JSON")
    ns = ap.parse_args()

    sources = _collect_sources(ns.sources, ns.src, ns.submissions)
    if not sources:
        raise SystemExit(f"未找到待评提交：请传入 .cpp 路径、--src 或将提交放入 {ns.submissions}。")

    prof: dict[str, Any] | None = None
    if not ns.skip_freeze_check:
        prof = verify_frozen_profile()
    profile_sha = common.digest_file(PROFILE_PATH) if PROFILE_PATH.is_file() else ""
    only_set = set(ns.only) if ns.only else None
    scenes, calib = load_official_scenes(only=only_set)

    official = bool(
        not ns.skip_freeze_check
        and prof is not None
        and prof.get("official_dataset_ready")
        and prof.get("calibration_ready")
        and not only_set
        and ns.threads == common.DEFAULT_THREADS
        and abs(ns.tl - common.DEFAULT_TIME_LIMIT_S) < 1e-9
        and ns.mem_mb == common.DEFAULT_MEM_LIMIT_MB
        and not ns.no_pin
        and len(scenes) == int(prof.get("official_slots", 24))
    )

    official_lb = LEADERBOARD_PATH.resolve()
    default_out = official_lb if official else (ROOT / "results" / "practice.json").resolve()
    out_path = Path(ns.out).resolve() if ns.out else default_out
    if not official and out_path == official_lb:
        ap.error("非正式/子集模式禁止覆写 results/leaderboard.json，请用 --out 指定其他路径。")

    _enable_sandbox(official, ns.mem_mb)

    reports: list[dict[str, Any]] = []
    for src in sources:
        sub_name = ns.name if (ns.name and len(sources) == 1) else Path(src).stem
        if not ns.quiet_cases:
            mode_tag = "正式串行评测" if official else "练习/子集评测"
            print(
                f"\n=== 《FMM?》{mode_tag}：{sub_name} ({len(scenes)} 场景, threads={ns.threads}, TL={ns.tl:.0f}s, mem={ns.mem_mb}MiB) ===",
                file=sys.stderr,
                flush=True,
            )
        rep = evaluate_official(
            src,
            submission_name=sub_name,
            threads=ns.threads,
            time_limit_s=ns.tl,
            mem_limit_mb=ns.mem_mb,
            pin_cores=not ns.no_pin,
            only=only_set,
            skip_freeze_check=True,  # already verified once above
            stream_progress=not ns.quiet_cases,
            profile_cfg=prof,
            profile_sha=profile_sha,
            scenes=scenes,
            calib=calib,
        )
        rep["official"] = official
        rep["profile_revision"] = prof.get("profile_revision", "unfrozen") if prof else "unverified"
        rep["profile_sha256"] = profile_sha
        reports.append(rep)

        print(
            f"\n[fmm_q] {sub_name}: status={rep['status']}  score={rep['score']:.2f}/100  "
            f"Pass={rep['pass_count']}/{rep['total_slots']}  "
            f"GeoMeanSpeedup={rep['geomean_speedup_passed']:.2f}x  "
            f"MaxSpeedup={rep['max_speedup_passed']:.2f}x  official={official}"
        )
        if rep.get("regime_scores"):
            print("  分体制得分:", json.dumps(rep["regime_scores"], ensure_ascii=False))

    payload = build_leaderboard_payload(
        reports,
        official=official,
        profile_cfg=prof,
        profile_sha=profile_sha,
        threads=ns.threads,
        time_limit_s=ns.tl,
        mem_limit_mb=ns.mem_mb,
        calib=calib,
    )
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")

    if ns.json_out:
        jout = Path(ns.json_out)
        jout.parent.mkdir(parents=True, exist_ok=True)
        jdata = reports[0] if len(reports) == 1 else payload
        jout.write_text(json.dumps(jdata, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
