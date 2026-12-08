# -*- coding: utf-8 -*-
"""Export clean contestant workspace for fmm_q (explicit PUBLIC_MAP whitelist + zero-spoiler check)."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_DESTINATION = ROOT.parent.parent / "contestant" / "fmm_q"
EMPTY_DIRS = ("results", "replays", "logs")

# Strict purity & zero-spoiler gate: forbids organizer terms AND internal regime codenames / private refs
SPOILER_PATTERN = re.compile(
    r"curved_manifold_dispersive|anisotropic_spectral_lowrank|multiscale_directional_wave|"
    r"critical_port_hamiltonian|chimera_hub_manifold_wave|chimera_cancellation_trap|"
    r"chimera_full_singularity|chimera_incompressible_core|"
    r"\bref_exact\b|\bref_dense_simd\b|\bref_strong\b|\boracle_fp64\b|"
    r"\borganizer\b|组委会|OPEN_ISSUES|HEAVY_TESTS|TanPowasd|Powasd|/data/ws|/data/home",
    re.IGNORECASE,
)
TEXT_SUFFIXES = {".md", ".txt", ".json", ".py", ".cpp", ".hpp", ".h"}

CORE_PUBLIC_MAP = (
    ("config/contestant_readme.md", "README.md"),
    ("config/public_format.json", "config/format.json"),
    ("data/include/fmm_q.hpp", "data/include/fmm_q.hpp"),
    ("agents/submissions/.gitkeep", "agents/submissions/.gitkeep"),
    ("agents/starter.cpp", "agents/starter.cpp"),
    ("agents/baselines/imex_cgnr_omp.cpp", "agents/baselines/imex_cgnr_omp.cpp"),
    ("engine/common.py", "engine/common.py"),
    ("engine/policy.py", "engine/policy.py"),
    ("engine/protocol.hpp", "engine/protocol.hpp"),
    ("engine/driver.cpp", "engine/driver.cpp"),
    ("engine/host_runner.cpp", "engine/host_runner.cpp"),
    ("engine/metric.py", "engine/metric.py"),
    ("engine/runner.py", "engine/runner.py"),
    ("scripts/spar.py", "scripts/spar.py"),
    ("data/samples/manifest.json", "data/samples/manifest.json"),
)

SAMPLE_BIN_MAP = tuple(
    item
    for i in range(1, 9)
    for item in (
        (f"data/samples/specimen_{i}.bin", f"data/samples/specimen_{i}.bin"),
        (f"data/samples/specimen_{i}.ref.bin", f"data/samples/specimen_{i}.ref.bin"),
    )
)


def source_file(root: Path, relative: str) -> Path:
    path = (root / relative).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        raise ValueError(f"Invalid or missing public file: {relative}")
    return path


def export_kit(
    destination: Path,
    root: Path = ROOT,
    make_zip: bool = False,
    force: bool = False,
    skip_large_data: bool | None = None,
) -> Path:
    root = Path(root).resolve()
    destination = Path(destination).resolve()
    archive = destination.with_name(destination.name + ".zip")
    if destination.is_relative_to(root):
        raise ValueError(f"Contestant folder must be outside source directory: {destination}")

    if skip_large_data is None:
        skip_large_data = os.environ.get("AVL_PACK_SKIP_LARGE_DATA", "").strip() in ("1", "true", "TRUE", "yes")

    public_entries = list(CORE_PUBLIC_MAP)
    if not skip_large_data:
        public_entries.extend(SAMPLE_BIN_MAP)

    sources = [(src_rel, dst_rel, source_file(root, src_rel)) for src_rel, dst_rel in public_entries]

    if destination.exists():
        if not force:
            raise ValueError(f"Output already exists; choose a fresh folder or pass --force: {destination}")
        shutil.rmtree(destination)

    if make_zip and archive.exists():
        if not force:
            raise ValueError(f"Archive already exists: {archive}")
        archive.unlink()

    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".contestant-kit-", dir=destination.parent) as tmp:
        staging = Path(tmp) / "kit"
        for _, dst_rel, src_path in sources:
            target = staging / dst_rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src_path, target)
            if target.suffix.lower() in TEXT_SUFFIXES:
                text = target.read_text(encoding="utf-8", errors="replace")
                m = SPOILER_PATTERN.search(text)
                if m:
                    raise ValueError(f"Spoiler/purity leak {m.group(0)!r} detected in exported file: {dst_rel}")

        (staging / "config" / "workspace.json").write_text(
            json.dumps({"format": "afb-contestant-workspace/1", "mode": "contestant"}, indent=2) + "\n",
            encoding="utf-8",
            newline="\n",
        )
        for d in EMPTY_DIRS:
            (staging / d).mkdir(exist_ok=True)
            (staging / d / ".gitkeep").write_text("", encoding="utf-8", newline="\n")

        hashes = {
            p.relative_to(staging).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(staging.rglob("*"))
            if p.is_file()
        }
        inventory = {
            "format": "afb-contestant-kit/2",
            "submission": "agents/submissions/my_solution.cpp",
            "unified_submission": "../submissions/fmm_q.cpp",
            "files": hashes,
        }
        (staging / "manifest.json").write_text(
            json.dumps(inventory, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
            newline="\n",
        )
        if make_zip:
            with zipfile.ZipFile(Path(tmp) / "kit.zip", "w", zipfile.ZIP_DEFLATED) as zf:
                for p in sorted(staging.rglob("*")):
                    if p.is_file():
                        zf.write(p, p.relative_to(staging).as_posix())
        shutil.move(str(staging), str(destination))
        if make_zip:
            shutil.move(str(Path(tmp) / "kit.zip"), str(archive))
    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=DEFAULT_DESTINATION)
    parser.add_argument("--zip", action="store_true")
    parser.add_argument("--force", action="store_true")
    parser.add_argument("--skip-large-data", action="store_true")
    args = parser.parse_args()
    try:
        dest = export_kit(
            args.out,
            make_zip=args.zip,
            force=args.force,
            skip_large_data=True if args.skip_large_data else None,
        )
    except (ValueError, OSError, KeyError) as exc:
        parser.error(str(exc))
    print("Contestant folder:", dest)
    print("Submission:", "../submissions/fmm_q.cpp")


if __name__ == "__main__":
    main()
