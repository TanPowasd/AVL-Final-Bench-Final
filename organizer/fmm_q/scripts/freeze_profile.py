# -*- coding: utf-8 -*-
"""生成并锁定《FMM?》（fmm_q）的 config/scoring_v2.json（含全部引擎、参考与测试数据 SHA-256）。"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import time

ROOT = Path(__file__).resolve().parent.parent
PROFILE_PATH = ROOT / "config" / "scoring_v2.json"

CORE_FROZEN_FILES = [
    "config/format.json",
    "config/public_format.json",
    "data/include/fmm_q.hpp",
    "engine/common.py",
    "engine/policy.py",
    "engine/protocol.hpp",
    "engine/driver.cpp",
    "engine/host_runner.cpp",
    "engine/oracle_fp64.cpp",
    "engine/generator.py",
    "engine/runner.py",
    "engine/metric.py",
    "agents/starter.cpp",
    "agents/baselines/imex_cgnr_omp.cpp",
    "agents/reference/ref_exact.cpp",
    "agents/reference/ref_dense_simd.cpp",
    "agents/reference/ref_strong.cpp",
]


def _sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def freeze_profile(revision: str, include_calibration: bool = True) -> dict:
    frozen: dict[str, str] = {}
    for rel in CORE_FROZEN_FILES:
        p = ROOT / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing core file to freeze: {rel}")
        frozen[rel] = _sha256(p)

    # Include public samples manifest + binaries if present
    samples_dir = ROOT / "data" / "samples"
    if (samples_dir / "manifest.json").is_file():
        frozen["data/samples/manifest.json"] = _sha256(samples_dir / "manifest.json")
        for p in sorted(samples_dir.glob("specimen_*.bin")):
            frozen[p.relative_to(ROOT).as_posix()] = _sha256(p)

    # Include official dataset if present
    official_dir = ROOT / "data" / "official"
    official_ready = False
    if (official_dir / "manifest.json").is_file():
        m = json.loads((official_dir / "manifest.json").read_text(encoding="utf-8"))
        slots = m.get("slots", [])
        frozen["data/official/manifest.json"] = _sha256(official_dir / "manifest.json")
        for sl in slots:
            for key in ("file", "ref_file"):
                fp = official_dir / sl[key]
                if fp.is_file():
                    frozen[fp.relative_to(ROOT).as_posix()] = _sha256(fp)
        official_ready = len(slots) == 24 and all(
            (official_dir / sl["file"]).is_file() and (official_dir / sl["ref_file"]).is_file()
            for sl in slots
        )

    calib_path = ROOT / "config" / "calibration.json"
    calib_ready = False
    if include_calibration and calib_path.is_file():
        c = json.loads(calib_path.read_text(encoding="utf-8"))
        calib_ready = c.get("mode") == "official" and len(c.get("slots", [])) == 24
        frozen["config/calibration.json"] = _sha256(calib_path)

    profile = {
        "version": "fmm_q_v2",
        "profile_revision": revision,
        "frozen_at_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "problem": "fmm_q",
        "submission_ext": ".cpp",
        "evaluation_protocol": "serial_8core_90s_4gate_speedup_curve",
        "official_slots": 24,
        "threads": 8,
        "time_limit_s": 90.0,
        "memory_limit_mb": 1024,
        "max_score": 100,
        "scoring_exponent_p": 0.58,
        "official_dataset_ready": official_ready,
        "calibration_ready": calib_ready,
        "frozen_files": frozen,
    }
    PROFILE_PATH.write_text(json.dumps(profile, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
    return profile


def main() -> None:
    ap = argparse.ArgumentParser(description="冻结《FMM?》config/scoring_v2.json 哈希清单")
    ap.add_argument("--revision", default="2026-11-25-fmmq-v2.8-candidate")
    ap.add_argument("--no-calib", action="store_true")
    ns = ap.parse_args()
    prof = freeze_profile(ns.revision, include_calibration=not ns.no_calib)
    print(
        f"已冻结 {PROFILE_PATH} (revision={prof['profile_revision']}, "
        f"files={len(prof['frozen_files'])}, official_ready={prof['official_dataset_ready']}, "
        f"calib_ready={prof['calibration_ready']})"
    )


if __name__ == "__main__":
    main()
