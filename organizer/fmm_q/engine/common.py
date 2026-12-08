# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）C++20 编译、主机驱动缓存、硬件指纹与沙盒接口封装。"""
from __future__ import annotations

from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from typing import Any

IS_WIN = os.name == "nt"
_PROBLEM_ROOT = Path(__file__).resolve().parent.parent
_BUILD_LOCK = threading.Lock()
_BIN_CACHE: dict[str, str] = {}

DEFAULT_THREADS = 8
DEFAULT_TIME_LIMIT_S = 90.0
DEFAULT_HELLO_MS = 500.0
DEFAULT_MEM_LIMIT_MB = 1024
DEFAULT_STACK_BYTES_WIN = 16 * 1024 * 1024  # 16 MiB per §5.1


def compute_shm_bytes(N: int, Dp: int, C: int, max_patch_count: int | None = None) -> int:
    """严格与 protocol.hpp:compute_shm_layout 对齐的 64B 对齐共享区字节数计算。"""
    if max_patch_count is None:
        max_patch_count = max(1, int(N) // 128)
    align64 = lambda v: (int(v) + 63) & ~63
    cursor = 192  # exact sizeof(ShmHeader)
    for elems in (
        N * Dp, N * Dp, N, N, N, C * C, C * C, N * C, Dp,
        max_patch_count, max_patch_count * Dp, max_patch_count * Dp, max_patch_count, max_patch_count,
        N * C, N * C,
    ):
        cursor = align64(cursor)
        if elems > 0:
            cursor = align64(cursor + elems * 4)
    return (cursor + 4095) & ~4095


def compute_max_shm_bytes(scenes: list[dict[str, Any]]) -> int:
    """按 §4.3 返回场景集合中最大的合法共享区尺寸。"""
    best = 0
    for sc in scenes:
        n = int(sc.get("N") or 0)
        dp = int(sc.get("Dp") or 0)
        c = int(sc.get("C") or 0)
        if n > 0 and dp > 0 and c > 0:
            best = max(best, compute_shm_bytes(n, dp, c))
    return best


@dataclass
class CompileResult:
    ok: bool
    exe_path: str
    log: str
    elapsed_ms: float
    cmd: list[str]


def find_cxx() -> str:
    return os.environ.get("CXX", "g++")


def writable_temp_root(fallback_root: str | Path | None = None) -> Path:
    """优先使用系统临时目录；若处于禁写临时目录沙箱则回退至 logs/.tmp。"""
    try:
        sys_tmp = Path(tempfile.gettempdir())
        probe = sys_tmp / f".afb_fmmq_probe_{os.getpid()}_{time.time_ns()}"
        probe.write_bytes(b"")
        probe.unlink(missing_ok=True)
        return sys_tmp
    except OSError:
        base = Path(fallback_root).resolve() if fallback_root else _PROBLEM_ROOT
        alt = base / "logs" / ".tmp"
        alt.mkdir(parents=True, exist_ok=True)
        return alt


def digest_file(path: str | Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def compile_cpp(
    sources: list[str | Path],
    out_exe: str | Path,
    *,
    include_dirs: list[str | Path] | None = None,
    openmp: bool = True,
    extra_flags: list[str] | None = None,
    timeout_sec: float = 90.0,
    use_sandbox_wrap: bool = True,
) -> CompileResult:
    cxx = find_cxx()
    out_str = str(out_exe)
    if IS_WIN and not out_str.lower().endswith(".exe"):
        out_str += ".exe"
    out_abs = os.path.abspath(out_str)
    os.makedirs(os.path.dirname(out_abs), exist_ok=True)

    cmd = [cxx, "-std=gnu++20", "-O3", "-march=native", "-pipe"]
    if openmp:
        cmd.append("-fopenmp")
    if IS_WIN:
        cmd.append(f"-Wl,--stack,{DEFAULT_STACK_BYTES_WIN}")
    for inc in include_dirs or []:
        cmd.extend(["-I", os.path.abspath(str(inc))])
    if extra_flags:
        cmd.extend(extra_flags)
    cmd.extend(os.path.abspath(str(s)) for s in sources)
    cmd.extend(["-o", out_abs])

    wrap = os.environ.get("AVL_SANDBOX_WRAP") if use_sandbox_wrap else None
    if wrap:
        cmd = [wrap, "--compile", *cmd]

    t0 = time.perf_counter()
    try:
        proc = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout_sec,
        )
        elapsed_ms = (time.perf_counter() - t0) * 1000.0
        log = ((proc.stdout or "") + "\n" + (proc.stderr or "")).strip()
        return CompileResult(
            ok=(proc.returncode == 0 and os.path.isfile(out_abs)),
            exe_path=out_abs,
            log=log,
            elapsed_ms=elapsed_ms,
            cmd=cmd,
        )
    except subprocess.TimeoutExpired:
        elapsed_ms = (time.perf_counter() - t0) * 1000.0
        return CompileResult(
            ok=False,
            exe_path=out_abs,
            log="Compilation timed out",
            elapsed_ms=elapsed_ms,
            cmd=cmd,
        )


def compile_submission(
    src_path: str | Path,
    build_dir: str | Path,
    root: str | Path = _PROBLEM_ROOT,
    *,
    use_sandbox_wrap: bool = True,
) -> CompileResult:
    """将选手提交单文件与受测驱动 driver.cpp 链接为独立子进程二进制。"""
    root_p = Path(root).resolve()
    driver_cpp = root_p / "engine" / "driver.cpp"
    inc_dir = root_p / "data" / "include"
    eng_dir = root_p / "engine"
    if not driver_cpp.is_file():
        raise FileNotFoundError(f"Missing driver.cpp: {driver_cpp}")
    out_exe = Path(build_dir) / ("fmm_q_driver.exe" if IS_WIN else "fmm_q_driver")
    return compile_cpp(
        [driver_cpp, Path(src_path).resolve()],
        out_exe,
        include_dirs=[inc_dir, eng_dir],
        openmp=True,
        use_sandbox_wrap=use_sandbox_wrap,
    )


def _ensure_cached_engine_binary(
    name: str,
    src_rel: str,
    deps_rel: list[str],
    *,
    openmp: bool,
    root: Path = _PROBLEM_ROOT,
) -> str:
    root_p = Path(root).resolve()
    src = root_p / src_rel
    if not src.is_file():
        raise FileNotFoundError(f"Missing engine C++ source: {src}")
    h = hashlib.sha256()
    h.update(find_cxx().encode("utf-8"))
    h.update(b"|openmp=" + (b"1" if openmp else b"0"))
    for rel in [src_rel, *deps_rel]:
        p = root_p / rel
        if p.is_file():
            h.update(rel.encode("utf-8"))
            h.update(p.read_bytes())
    digest = h.hexdigest()[:16]
    key = f"fmmq_{name}_{digest}"

    with _BUILD_LOCK:
        cached = _BIN_CACHE.get(key)
        if cached and os.path.isfile(cached):
            return cached
        cache_dir = writable_temp_root(root_p) / "afb_fmm_q_bin"
        cache_dir.mkdir(parents=True, exist_ok=True)
        ext = ".exe" if IS_WIN else ""
        target = cache_dir / f"{key}{ext}"
        if target.is_file():
            _BIN_CACHE[key] = str(target)
            return str(target)
        tmp_out = cache_dir / f".tmp_{key}_{os.getpid()}_{time.time_ns()}{ext}"
        res = compile_cpp(
            [src],
            tmp_out,
            include_dirs=[root_p / "engine", root_p / "data" / "include"],
            openmp=openmp,
            use_sandbox_wrap=False,
        )
        if not res.ok:
            raise RuntimeError(f"Failed to compile {src_rel}:\n{res.log}")
        try:
            os.replace(res.exe_path, target)
        except OSError:
            if not target.is_file():
                shutil.copyfile(res.exe_path, target)
            try:
                os.unlink(res.exe_path)
            except OSError:
                pass
        _BIN_CACHE[key] = str(target)
        return str(target)


def ensure_host_runner(root: str | Path = _PROBLEM_ROOT) -> str:
    return _ensure_cached_engine_binary(
        "host_runner",
        "engine/host_runner.cpp",
        ["engine/protocol.hpp"],
        openmp=False,
        root=Path(root),
    )


def detect_hardware_fingerprint() -> dict[str, Any]:
    """收集当前评测机的硬件拓扑、编译器版本与平台摘要，写入 calibration.json。"""
    cxx = find_cxx()
    cxx_ver = ""
    try:
        p = subprocess.run([cxx, "--version"], capture_output=True, text=True, timeout=5)
        cxx_ver = (p.stdout or p.stderr or "").splitlines()[0].strip() if (p.stdout or p.stderr) else ""
    except Exception:
        pass

    cpu_name = platform.processor() or platform.machine()
    physical_cores = None
    ram_gib = None
    if IS_WIN:
        try:
            ps = subprocess.run(
                [
                    "powershell", "-NoProfile", "-Command",
                    "$p = Get-CimInstance Win32_Processor | Select-Object -First 1 Name,NumberOfCores,NumberOfLogicalProcessors; "
                    "$m = (Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory; "
                    "@{name=$p.Name;cores=$p.NumberOfCores;logical=$p.NumberOfLogicalProcessors;ram=$m} | ConvertTo-Json -Compress",
                ],
                capture_output=True, text=True, timeout=10,
            )
            if ps.returncode == 0 and ps.stdout.strip():
                info = json.loads(ps.stdout.strip())
                cpu_name = str(info.get("name") or cpu_name).strip()
                physical_cores = info.get("cores")
                if info.get("ram"):
                    ram_gib = round(float(info["ram"]) / (1024.0 ** 3), 2)
        except Exception:
            pass
    else:
        try:
            cpuinfo = Path("/proc/cpuinfo").read_text(encoding="utf-8", errors="replace")
            for line in cpuinfo.splitlines():
                if line.lower().startswith("model name"):
                    cpu_name = line.split(":", 1)[1].strip()
                    break
            core_pairs = set()
            phys_id, core_id = None, None
            for line in cpuinfo.splitlines():
                if line.startswith("physical id"):
                    phys_id = line.split(":", 1)[1].strip()
                elif line.startswith("core id"):
                    core_id = line.split(":", 1)[1].strip()
                elif not line.strip() and phys_id is not None and core_id is not None:
                    core_pairs.add((phys_id, core_id))
                    phys_id, core_id = None, None
            if core_pairs:
                physical_cores = len(core_pairs)
        except Exception:
            pass
        try:
            meminfo = Path("/proc/meminfo").read_text(encoding="utf-8", errors="replace")
            for line in meminfo.splitlines():
                if line.startswith("MemTotal:"):
                    kb = float(line.split()[1])
                    ram_gib = round(kb / (1024.0 ** 2), 2)
                    break
        except Exception:
            pass

    return {
        "os": platform.system(),
        "platform": platform.platform(),
        "machine": platform.machine(),
        "cpu_name": cpu_name,
        "physical_cores": physical_cores,
        "logical_processors": os.cpu_count(),
        "ram_gib": ram_gib,
        "compiler": cxx,
        "compiler_version": cxx_ver,
        "compile_flags": ["-std=gnu++20", "-O3", "-march=native", "-fopenmp", "-pipe"],
        "sandbox_wrap_active": bool(os.environ.get("AVL_SANDBOX_WRAP")),
    }
