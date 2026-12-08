# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）场景构造、FP32 序列化、匿名化与 §3.4 机制验收器。

内部模块（不导出至选手包）。覆盖 R1–R8 八种介质体制与五类查询组合。
"""
from __future__ import annotations

from dataclasses import dataclass, field
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile
from typing import Any

import numpy as np

import common

SCENARIO_MAGIC = b"FMMQSCN1"
SCENARIO_VERSION = 1

REGIME_CODENAMES = {
    "R1": "curved_manifold_dispersive",
    "R2": "anisotropic_spectral_lowrank",
    "R3": "multiscale_directional_wave",
    "R4": "critical_port_hamiltonian",
    "R5": "chimera_hub_manifold_wave",
    "R6": "chimera_cancellation_trap",
    "R7": "chimera_full_singularity",
    "R8": "chimera_incompressible_core",
}


@dataclass
class PatchBatch:
    node: np.ndarray    # int32 [m], strictly ascending
    P: np.ndarray       # float32 [m, Dp]
    Omega: np.ndarray   # float32 [m, Dp]
    Phi: np.ndarray     # float32 [m]
    Length: np.ndarray  # float32 [m]


@dataclass
class QuerySpec:
    stretch_base: float
    feedback_gain: float
    patch: PatchBatch | None
    X: np.ndarray  # float32 [N, C]


@dataclass
class GeneratedScenario:
    N: int
    Dp: int
    C: int
    Q: int
    beta: float
    sigma: float
    tau: float
    gamma_max: float
    tol: float
    flags: int
    P: np.ndarray             # float32 [N, Dp]
    Omega: np.ndarray         # float32 [N, Dp]
    Phi: np.ndarray           # float32 [N]
    Length: np.ndarray        # float32 [N]
    Gamma: np.ndarray         # float32 [N]
    Ks: np.ndarray            # float32 [C, C]
    W: np.ndarray             # float32 [C, C]
    B: np.ndarray             # float32 [N, C]
    EnvelopeAxis: np.ndarray  # float32 [Dp]
    queries: list[QuerySpec]
    private_meta: dict[str, Any] = field(default_factory=dict)


def _as_f32(arr: Any) -> np.ndarray:
    return np.asarray(arr, dtype=np.float32)


def _random_orthogonal(rng: np.random.Generator, dim: int) -> np.ndarray:
    mat = rng.normal(size=(dim, dim))
    q, r = np.linalg.qr(mat)
    diag = np.sign(np.diag(r))
    diag[diag == 0.0] = 1.0
    return (q * diag[None, :]).astype(np.float64)


def _normalize_channel_matrices(
    Ks: np.ndarray, W: np.ndarray, margin: float = 0.995
) -> tuple[np.ndarray, np.ndarray]:
    """确保 FP32 序列化后 Ks 严格对称且 FP64 谱范数 <= 1.0。"""
    ks64 = 0.5 * (np.asarray(Ks, dtype=np.float64) + np.asarray(Ks, dtype=np.float64).T)
    w64 = np.asarray(W, dtype=np.float64)
    ks_norm = float(np.linalg.norm(ks64, ord=2))
    if ks_norm > margin:
        ks64 = ks64 * (margin / ks_norm)
    w_norm = float(np.linalg.norm(w64, ord=2))
    if w_norm > margin:
        w64 = w64 * (margin / w_norm)

    ks32 = ks64.astype(np.float32)
    ks32 = np.float32(0.5) * (ks32 + ks32.T)
    w32 = w64.astype(np.float32)

    # Double-check FP64 spectral norm after FP32 rounding
    ks_chk = float(np.linalg.norm(ks32.astype(np.float64), ord=2))
    if ks_chk > 1.0:
        ks32 = (ks32.astype(np.float64) * (0.999 / ks_chk)).astype(np.float32)
        ks32 = np.float32(0.5) * (ks32 + ks32.T)
    w_chk = float(np.linalg.norm(w32.astype(np.float64), ord=2))
    if w_chk > 1.0:
        w32 = (w32.astype(np.float64) * (0.999 / w_chk)).astype(np.float32)
    return ks32, w32


def _pick_patch_queries(rng: np.random.Generator, Q: int, num_patches: int) -> list[int]:
    """按 §3.2 将 1-based q=2..Q（即 0-based 1..Q-1）均分并选择补丁查询索引。"""
    avail = list(range(1, Q))
    if num_patches <= 0 or not avail:
        return []
    k = min(num_patches, len(avail))
    base_len = len(avail) // k
    rem = len(avail) % k
    chosen: list[int] = []
    pos = 0
    for i in range(k):
        seg_len = base_len + (1 if i < rem else 0)
        seg = avail[pos : pos + seg_len]
        pos += seg_len
        chosen.append(int(seg[int(rng.integers(0, len(seg)))]))
    return sorted(chosen)


def _patch_batch_size(rng: np.random.Generator, N: int, prefer_upper: bool = False) -> int:
    lo = int(math.ceil(N / 512.0))
    hi = max(1, N // 128)
    lo = min(lo, hi)
    if prefer_upper:
        lo_eff = max(lo, int(math.ceil(0.65 * hi)))
        return int(rng.integers(lo_eff, hi + 1))
    return int(rng.integers(lo, hi + 1))


def _make_open_loop_stretches(rng: np.random.Generator, Q: int) -> list[float]:
    """R5-C / 公开开环标本：q=0 为 0.0；q>=1 在 [0,1] 内互异且相邻差 >= 0.2。"""
    vals: list[float] = [0.0]
    used: set[float] = {0.0}
    for _ in range(1, Q):
        prev = vals[-1]
        picked = None
        for _attempt in range(500):
            cand = float(np.float32(rng.uniform(0.05, 0.98)))
            if abs(cand - prev) >= 0.205 and all(abs(cand - u) >= 0.02 for u in used):
                picked = cand
                break
        if picked is None:
            # Deterministic fallback alternating low/high
            cand = float(np.float32(0.85 if prev < 0.5 else 0.15))
            while any(abs(cand - u) < 0.015 for u in used):
                cand = float(np.float32(cand + 0.023))
            picked = cand
        vals.append(picked)
        used.add(picked)
    return vals


def _build_channel_ops(rng: np.random.Generator, C: int, strong_noncomm: bool = False) -> tuple[np.ndarray, np.ndarray]:
    eigs = np.linspace(-0.94, 0.94, C, dtype=np.float64)
    if strong_noncomm:
        eigs = np.linspace(-0.96, 0.96, C, dtype=np.float64)
    Ks = np.diag(eigs)
    W = np.roll(np.eye(C, dtype=np.float64), 1, axis=0) * (0.95 if strong_noncomm else 0.93)
    # Add mild orthogonal mixing while keeping strong non-commutation with Ks
    if C >= 4:
        theta = 0.35 if strong_noncomm else 0.18
        rot = np.eye(C, dtype=np.float64)
        for i in range(0, C - 1, 2):
            c, s = math.cos(theta), math.sin(theta)
            rot[i, i], rot[i, i + 1] = c, -s
            rot[i + 1, i], rot[i + 1, i + 1] = s, c
        W = W @ rot
    return Ks, W


def _structured_drive(
    rng: np.random.Generator,
    N: int,
    C: int,
    q: int,
    *,
    spatial_basis: np.ndarray | None = None,
    base_scale: float = 1.0,
    noise_scale: float = 0.12,
    mean_pattern: np.ndarray | None = None,
) -> np.ndarray:
    if mean_pattern is None:
        base_pat = np.resize(np.array([1.0, 0.65, -0.55, 0.35, -0.75, 0.45, 0.25, -0.40]), C)
        # Rotate pattern per query so queries are genuinely distinct
        q_rot = np.roll(base_pat, (q * 3) % C) * (0.85 + 0.3 * ((q % 3) / 2.0))
    else:
        q_rot = np.asarray(mean_pattern, dtype=np.float64)
    X = np.tile(q_rot[None, :], (N, 1)) * base_scale
    if spatial_basis is not None:
        coeff = rng.normal(scale=0.35 * base_scale, size=(spatial_basis.shape[1], C))
        X = X + spatial_basis @ coeff
    X = X + rng.normal(scale=noise_scale * base_scale, size=(N, C))
    return X.astype(np.float64)


def _construct_raw_regime(
    regime: str,
    tier: str,
    N: int,
    Dp: int,
    C: int,
    Q: int,
    tol: float,
    seed: int,
    *,
    enable_patches: bool = False,
    num_patches: int = 3,
    patch_indices_override: list[int] | None = None,
    open_loop: bool = False,
    closed_loop: bool = False,
) -> dict[str, Any]:
    """在规范坐标系内构造指定体制的原始几何、参数与查询序列（未匿名化、未标定闭环增益）。"""
    rng = np.random.default_rng(seed)
    axis = np.zeros(Dp, dtype=np.float64)
    axis[0] = 1.0

    P = np.zeros((N, Dp), dtype=np.float64)
    Omega = np.zeros((N, Dp), dtype=np.float64)
    Phi = np.zeros(N, dtype=np.float64)
    Length = np.ones(N, dtype=np.float64)
    B = np.zeros((N, C), dtype=np.float64)
    Ks, W = _build_channel_ops(rng, C, strong_noncomm=(regime == "R4"))
    cancel_indices: list[int] = []

    patch_queries = (
        list(patch_indices_override)
        if patch_indices_override is not None
        else (_pick_patch_queries(rng, Q, num_patches) if enable_patches else [])
    )
    patch_set = set(patch_queries)

    if regime == "R1":
        # Curved low-d manifold (d_eff=2..3) nonlinearly embedded into R^Dp + strong local decay
        beta = 0.35
        sigma = float(rng.uniform(1.6, 2.9))
        tau = float(rng.uniform(1.8, 2.5))
        gamma_max = float(rng.uniform(0.83, 0.88))
        Gamma = rng.uniform(0.75 * gamma_max, gamma_max, size=N)

        t1 = rng.uniform(0.0, 2.0 * math.pi, size=N)
        t2 = rng.uniform(0.0, 2.0 * math.pi, size=N)
        r_maj, r_min = 3.2, 1.15
        P[:, 0] = (r_maj + r_min * np.cos(t2)) * np.cos(t1)
        P[:, 1] = (r_maj + r_min * np.cos(t2)) * np.sin(t1)
        P[:, 2] = r_min * np.sin(t2)
        if Dp > 3:
            P[:, 3] = 0.7 * np.sin(2.0 * t1) * np.cos(t2)
        if Dp > 4:
            P[:, 4] = 0.7 * np.cos(2.0 * t1) * np.sin(t2)
        for d in range(5, Dp):
            freq = 1.0 + (d % 3)
            P[:, d] = 0.35 * np.sin(freq * t1 + 0.5 * d * t2) + rng.normal(scale=0.02, size=N)
        P += rng.normal(scale=0.015, size=(N, Dp))

        # Scale length with N^(-1/2) so neighbor count stays ~50..140 (genuinely sparse)
        base_l = 0.42 * math.sqrt(4096.0 / float(N))
        Length = rng.uniform(0.75 * base_l, 1.30 * base_l, size=N)
        Omega = rng.normal(scale=0.35 / max(base_l, 0.08), size=(N, Dp)) * 0.25
        Phi = rng.uniform(-0.35, 0.35, size=N)
        B = rng.normal(scale=0.18, size=(N, C))
        basis = np.column_stack([np.cos(t1), np.sin(t1), np.cos(t2), np.sin(t2)])
        queries = [
            QuerySpec(0.0, 0.0, None, _as_f32(_structured_drive(rng, N, C, q, spatial_basis=basis)))
            for q in range(Q)
        ]

    elif regime == "R2":
        # Anisotropic spectral decay point cloud + large smooth length scales (100% dense) + high coupling
        beta = 0.40
        sigma = float(rng.uniform(0.7, 1.6))
        tau = float(rng.uniform(1.8, 2.8))
        gamma_max = float(rng.uniform(0.89, 0.94))
        Gamma = rng.uniform(0.82 * gamma_max, gamma_max, size=N)

        d_eff = 3
        scales = np.array([1.2, 0.95, 0.7] + [0.16 * (0.45 ** k) for k in range(max(0, Dp - d_eff))])[:Dp]
        P = rng.normal(size=(N, Dp)) * scales[None, :]
        Length = rng.uniform(1.5, 2.6, size=N)
        # Smooth low-rank wavevectors
        Omega[:, :d_eff] = 0.22 * P[:, :d_eff] + rng.normal(scale=0.05, size=(N, d_eff))
        if Dp > d_eff:
            Omega[:, d_eff:] = rng.normal(scale=0.02, size=(N, Dp - d_eff))
        Phi = 0.3 * np.sin(P[:, 0]) + rng.normal(scale=0.12, size=N)
        B = rng.normal(scale=0.15, size=(N, C))
        basis = np.column_stack([P[:, 0], P[:, 1], np.cos(P[:, 0]), np.sin(P[:, 1])])
        queries = [
            QuerySpec(0.0, 0.0, None, _as_f32(_structured_drive(rng, N, C, q, spatial_basis=basis)))
            for q in range(Q)
        ]

    elif regime == "R3":
        # Multiscale clusters + near-field + directional inter-cluster high-frequency waves
        beta = 0.35
        sigma = float(rng.uniform(2.2, 4.2))
        tau = float(rng.uniform(2.0, 2.8))
        gamma_max = float(rng.uniform(0.84, 0.90))
        Gamma = rng.uniform(0.78 * gamma_max, gamma_max, size=N)

        n_clusters = 16
        centers = rng.normal(scale=1.9, size=(n_clusters, Dp))
        centers[:, 0] = np.linspace(-3.2, 3.2, n_clusters)
        cluster_ids = np.arange(N) % n_clusters
        cluster_beams = rng.normal(scale=0.9, size=(n_clusters, Dp))
        cluster_beams /= np.maximum(np.linalg.norm(cluster_beams, axis=1, keepdims=True), 1e-6)
        cluster_beams *= rng.uniform(1.4, 2.6, size=(n_clusters, 1))

        P = centers[cluster_ids] + rng.normal(scale=0.18, size=(N, Dp))
        # 75% tight near-field cluster nodes, 25% medium-range directional wave radiators
        is_beam = (np.arange(N) // n_clusters) % 4 == 0
        Length = np.where(is_beam, rng.uniform(1.1, 1.75, size=N), rng.uniform(0.22, 0.38, size=N))
        Omega = cluster_beams[cluster_ids] * np.where(is_beam[:, None], 1.0, 0.35) + rng.normal(scale=0.06, size=(N, Dp))
        Phi = 0.25 * (cluster_ids / float(n_clusters)) + rng.normal(scale=0.08, size=N)
        B = rng.normal(scale=0.18, size=(N, C))

        # Track live state to construct meaningful cross-boundary patches
        P_cur, Om_cur, Ph_cur, L_cur = P.copy(), Omega.copy(), Phi.copy(), Length.copy()
        basis = np.column_stack([P[:, 0] * 0.3, P[:, 1] * 0.3, np.cos(cluster_ids)])
        queries = []
        patch_batch_idx = 0
        for q in range(Q):
            pb = None
            if q in patch_set:
                m = _patch_batch_size(rng, N, prefer_upper=True)
                target_cluster = (patch_batch_idx * 3 + 1) % n_clusters
                dest_cluster = (target_cluster + 5) % n_clusters
                cand_nodes = np.where(cluster_ids == target_cluster)[0]
                if len(cand_nodes) < m:
                    extra = np.where(cluster_ids == (target_cluster + 1) % n_clusters)[0]
                    cand_nodes = np.concatenate([cand_nodes, extra])
                chosen = np.sort(rng.choice(cand_nodes, size=m, replace=False)).astype(np.int32)
                new_P = centers[dest_cluster][None, :] + rng.normal(scale=0.18, size=(m, Dp))
                new_Om = -cluster_beams[dest_cluster][None, :] * 1.15 + rng.normal(scale=0.12, size=(m, Dp))
                new_Ph = Ph_cur[chosen] + math.pi * 0.85
                new_L = np.clip(L_cur[chosen] * 1.45, 0.25, 2.2)
                P_cur[chosen] = new_P
                Om_cur[chosen] = new_Om
                Ph_cur[chosen] = new_Ph
                L_cur[chosen] = new_L
                pb = PatchBatch(chosen, new_P.copy(), new_Om.copy(), new_Ph.copy(), new_L.copy())
                patch_batch_idx += 1
            Xq = _structured_drive(rng, N, C, q, spatial_basis=basis)
            queries.append(QuerySpec(0.0, 0.0, pb, _as_f32(Xq)))

    elif regime == "R4":
        # Critical Port-Hamiltonian: strong dispersion sigma in [4.8, 7.2], gamma_max in [0.92, 0.96], tau in [3.2, 4.4]
        beta = 0.35
        sigma = float(rng.uniform(4.8, 7.2))
        tau = float(rng.uniform(3.2, 4.4))
        gamma_max = float(rng.uniform(0.92, 0.955))
        Gamma = rng.uniform(0.90 * gamma_max, gamma_max, size=N)

        # Structured 2D/3D manifold clusters (compressible spatially so solver must tackle stiffness!)
        n_clusters = 12
        angles = np.linspace(0.0, 2.0 * math.pi, n_clusters, endpoint=False)
        centers = np.zeros((n_clusters, Dp), dtype=np.float64)
        centers[:, 0] = 2.5 * np.cos(angles)
        centers[:, 1] = 2.5 * np.sin(angles)
        if Dp > 2:
            centers[:, 2] = 0.8 * np.sin(2.0 * angles)
        cids = np.arange(N) % n_clusters
        P = centers[cids] + rng.normal(scale=0.22, size=(N, Dp)) * np.array([1.0, 1.0, 0.6] + [0.05] * max(0, Dp - 3))[:Dp]
        Length = rng.uniform(0.45, 0.90, size=N)
        Omega = rng.normal(scale=0.45, size=(N, Dp)) * np.array([1.0, 1.0, 0.5] + [0.05] * max(0, Dp - 3))[:Dp]
        Phi = 0.4 * np.sin(angles[cids]) + rng.normal(scale=0.1, size=N)
        B = rng.normal(scale=0.20, size=(N, C))
        basis = np.column_stack([P[:, 0] * 0.4, P[:, 1] * 0.4])
        queries = [
            QuerySpec(0.0, 0.0, None, _as_f32(_structured_drive(rng, N, C, q, spatial_basis=basis, base_scale=1.1)))
            for q in range(Q)
        ]

    elif regime == "R5":
        # Chimera I: 4-5% large-scale Hubs + multiple twisted manifold ribbons + cross-ribbon wave vectors
        beta = 0.35
        sigma = float(rng.uniform(1.8, 3.2))
        tau = float(rng.uniform(1.8, 2.6))
        gamma_max = float(rng.uniform(0.84, 0.90))
        Gamma = rng.uniform(0.78 * gamma_max, gamma_max, size=N)

        n_hubs = max(16, int(round(0.045 * N)))
        n_ribbons = 4
        # Ribbon nodes placed at distinct axial positions along axis e_0 so stretch lambda modulates inter-ribbon & hub coupling!
        ribbon_x = np.linspace(-1.4, 1.4, n_ribbons)
        r_idx = np.arange(N) % n_ribbons
        s_param = rng.uniform(0.0, 2.0 * math.pi, size=N)

        P[:, 0] = ribbon_x[r_idx] + rng.normal(scale=0.12, size=N)
        P[:, 1] = 1.6 * np.cos(s_param + 0.4 * r_idx) + rng.normal(scale=0.06, size=N)
        P[:, 2] = 1.6 * np.sin(s_param + 0.4 * r_idx) + rng.normal(scale=0.06, size=N)
        for d in range(3, Dp):
            P[:, d] = 0.35 * np.sin((d - 1) * s_param + 0.6 * r_idx) + rng.normal(scale=0.02, size=N)

        base_l = 0.34 * math.sqrt(4096.0 / float(N))
        Length = rng.uniform(0.8 * base_l, 1.25 * base_l, size=N)
        # Hub nodes have large scale bridging all ribbons along e_0!
        P[:n_hubs, 0] = rng.uniform(-1.5, 1.5, size=n_hubs)
        Length[:n_hubs] = rng.uniform(1.6, 2.5, size=n_hubs)

        # If open-loop stretch is active, also keep ribbon lengths moderate along e_0 so stretch changes coupling strongly
        if open_loop:
            Length[n_hubs:] = rng.uniform(0.75, 1.25, size=N - n_hubs)
            Length[:n_hubs] = rng.uniform(1.8, 2.6, size=n_hubs)

        Omega[:, 0] = 0.65 * np.where(r_idx % 2 == 0, 1.0, -1.0) + rng.normal(scale=0.1, size=N)
        Omega[:, 1:3] = 0.45 * np.column_stack([-np.sin(s_param), np.cos(s_param)])
        Phi = 0.4 * r_idx + rng.normal(scale=0.08, size=N)
        B = rng.normal(scale=0.15, size=(N, C))

        stretches = _make_open_loop_stretches(rng, Q) if open_loop else [0.0] * Q
        basis = np.column_stack([P[:, 0] * 0.4, np.cos(s_param), np.sin(s_param)])
        queries = [
            QuerySpec(stretches[q], 0.0, None, _as_f32(_structured_drive(rng, N, C, q, spatial_basis=basis)))
            for q in range(Q)
        ]

    elif regime == "R6":
        # Chimera II: Cancellation Trap
        # Background region I (first n_bg nodes, multiple of 3) has B[I] = 0, arranged in tight 120-degree
        # 3-node phase triplets (0, 2pi/3, 4pi/3): exact cancellation in FP64 (kappa_cancel in [15, 32]),
        # while symmetric INT8 quantization breaks 3-way cancellation (no odd-symmetry error cancellation!)
        # producing INT8 error >> 2*tol with bg dispersive <= bg source norm.
        beta = 0.30
        sigma = float(rng.uniform(0.22, 0.34))
        tau = float(rng.uniform(2.2, 3.0))
        gamma_max = float(rng.uniform(0.84, 0.88))

        n_bg = (int(0.84 * N) // 3) * 3
        n_triplets = n_bg // 3
        n_core = N - n_bg
        cancel_indices = list(range(n_bg))

        Gamma = np.empty(N, dtype=np.float64)
        Gamma[:n_bg] = rng.uniform(0.79, 0.84, size=n_bg)
        Gamma[n_bg:] = rng.uniform(0.95 * gamma_max, gamma_max, size=n_core)

        # Group triplets into clouds (~650 nodes/cloud) with Dp-invariant spread:
        # close triplet partners have high kernel weight relative to cloud peers ->
        # high cancellation kappa_cancel in [18, 35] AND comfortable INT8 error (> 3.5x tol even at tol=2e-3)!
        n_groups = max(4, N // 650)
        g_centers = rng.normal(scale=4.5 / math.sqrt(float(Dp)), size=(n_groups, Dp))
        g_centers[:, 0] = np.linspace(-6.0, 6.0, n_groups)

        tri_groups = np.arange(n_triplets) % n_groups
        cloud_std = 0.88 / math.sqrt(float(Dp))
        tri_pos = g_centers[tri_groups] + rng.normal(scale=cloud_std, size=(n_triplets, Dp))
        eps1 = rng.normal(scale=0.008 / math.sqrt(float(Dp)), size=(n_triplets, Dp))
        eps2 = rng.normal(scale=0.008 / math.sqrt(float(Dp)), size=(n_triplets, Dp))

        P[0:n_bg:3] = tri_pos
        P[1:n_bg:3] = tri_pos + eps1
        P[2:n_bg:3] = tri_pos + eps2

        group_phi = rng.uniform(-math.pi, math.pi, size=n_groups)
        base_tri_phi = group_phi[tri_groups] + rng.normal(scale=0.18, size=n_triplets)
        Phi[0:n_bg:3] = base_tri_phi
        Phi[1:n_bg:3] = base_tri_phi + (2.0 * math.pi / 3.0)
        Phi[2:n_bg:3] = base_tri_phi + (4.0 * math.pi / 3.0)

        tri_l = rng.uniform(0.43, 0.49, size=n_triplets)
        Length[0:n_bg:3] = tri_l
        Length[1:n_bg:3] = tri_l
        Length[2:n_bg:3] = tri_l * 1.055

        Omega[:n_bg] = rng.normal(scale=0.04 / math.sqrt(float(Dp)), size=(n_bg, Dp))
        B[:n_bg] = 0.0  # Strict §3.4 requirement: B_I = 0 on background cancellation region!

        # Resonant core nodes in separate high-coupling resonant pockets
        core_groups = np.arange(n_core) % n_groups
        core_centers = g_centers.copy()
        core_centers[:, 0] += 15.0
        P[n_bg:] = core_centers[core_groups] + rng.normal(scale=0.25 / math.sqrt(float(Dp)), size=(n_core, Dp))
        Length[n_bg:] = rng.uniform(0.55, 0.85, size=n_core)
        Omega[n_bg:] = rng.normal(scale=0.30 / math.sqrt(float(Dp)), size=(n_core, Dp))
        Phi[n_bg:] = rng.uniform(-0.2, 0.2, size=n_core)
        B[n_bg:] = rng.normal(scale=0.25, size=(n_core, C))

        P_cur, Om_cur, Ph_cur, L_cur = P.copy(), Omega.copy(), Phi.copy(), Length.copy()
        queries = []
        patch_batch_idx = 0
        for q in range(Q):
            pb = None
            if q in patch_set:
                # §3.2: R6-B/C ONLY updates Phi or Omega, strictly preserving P, Length, and B_I = 0!
                m = _patch_batch_size(rng, N, prefer_upper=True)
                avail_tri0 = np.arange(0, n_bg, 3)
                start = (patch_batch_idx * m) % max(1, len(avail_tri0) - m)
                chosen = np.sort(avail_tri0[start : start + m]).astype(np.int32)
                new_P = P_cur[chosen].copy()      # Unchanged!
                new_L = L_cur[chosen].copy()      # Unchanged!
                new_Ph = Ph_cur[chosen] + math.pi  # Breaks 3-way cancellation locally!
                new_Om = Om_cur[chosen] + rng.normal(scale=0.25, size=(m, Dp))
                Ph_cur[chosen] = new_Ph
                Om_cur[chosen] = new_Om
                pb = PatchBatch(chosen, new_P, new_Om, new_Ph, new_L)
                patch_batch_idx += 1

            Xq = np.empty((N, C), dtype=np.float64)
            pat = np.resize(np.array([1.0, 0.55, -0.60, 0.40, -0.50, 0.35, 0.70, -0.30]), C)
            pat = np.roll(pat, (q * 2) % C)
            tri_drive = pat[None, :] + rng.normal(scale=0.07, size=(n_triplets, C))
            Xq[0:n_bg:3] = tri_drive
            Xq[1:n_bg:3] = tri_drive + rng.normal(scale=0.003, size=(n_triplets, C))
            Xq[2:n_bg:3] = tri_drive * 1.045 + rng.normal(scale=0.003, size=(n_triplets, C))
            Xq[n_bg:] = (pat[None, :] * 0.55) + rng.normal(scale=0.08, size=(n_core, C))
            queries.append(QuerySpec(0.0, 0.0, pb, _as_f32(Xq)))

    elif regime == "R7":
        # Chimera III: Four-way fully coupled singularity!
        # Two-band manifold along axis e_0 + 2% global Hubs + directional beams + local cancellation sub-region
        beta = 0.40
        if closed_loop:
            # B/C-tier & closed-loop specimen candidate window from §3.1 & §8.1
            sigma = float(rng.uniform(2.2, 3.0))
            gamma_max = float(rng.uniform(0.84, 0.875))
            tau = float(rng.uniform(1.9, 2.4))
        else:
            # A-tier static window from §3.1
            sigma = float(rng.uniform(4.2, 6.2))
            gamma_max = float(rng.uniform(0.86, 0.90))
            tau = float(rng.uniform(2.2, 3.0))

        Gamma = rng.uniform(0.95 * gamma_max, gamma_max, size=N)

        # Two main bands at e_0 = -0.9 and +0.9, matching axial span to Length ~ 1.0 so M = max |u^T p| / l ~ O(1)!
        half = N // 2
        P = rng.normal(scale=0.055, size=(N, Dp))
        P[:half, 0] -= 0.90
        P[half:, 0] += 0.90
        # Transverse curved manifold structure in dims 1..min(3, Dp-1)
        t_ang = rng.uniform(0.0, 2.0 * math.pi, size=N)
        if Dp > 1:
            P[:, 1] += 0.25 * np.cos(t_ang)
        if Dp > 2:
            P[:, 2] += 0.25 * np.sin(t_ang)

        Length = np.ones(N, dtype=np.float64) * rng.uniform(0.96, 1.06, size=N)
        Phi = rng.normal(scale=0.04, size=N)
        Phi[:half] += 0.5 * math.pi

        # 2% Global Hubs (larger length scale bridging both bands!)
        hub_indices = np.arange(0, N, max(1, N // max(8, int(round(0.02 * N)))))
        Length[hub_indices] = rng.uniform(2.0, 2.5, size=len(hub_indices))

        # Far-field directional wave beams on 15% of non-hub nodes (mostly transverse to preserve strong inter-band feedback)
        Omega = rng.normal(scale=0.04, size=(N, Dp))
        beam_mask = (np.arange(N) % 7 == 1)
        beam_mask[hub_indices] = False
        if Dp > 1:
            Omega[beam_mask, 1] += 0.65 * np.where(np.arange(N)[beam_mask] < half, 1.0, -1.0)
        if Dp > 2:
            Omega[beam_mask, 2] += 0.45

        # Local cancellation sub-region (~6% of nodes in tight opposing-phase pairs)
        n_canc_pairs = max(4, int(0.03 * N))
        canc_start = half // 2
        for k in range(n_canc_pairs):
            a = canc_start + 2 * k
            b = a + 1
            if b < half and a not in hub_indices and b not in hub_indices:
                P[b] = P[a] + rng.normal(scale=0.008, size=Dp)
                Phi[b] = Phi[a] + math.pi + 0.08
                Length[b] = Length[a]

        B = np.zeros((N, C), dtype=np.float64)

        # Build Ks & W aligned with check_coupled_feedback.py R7 window!
        spec = np.resize(np.array([-0.90, -0.40, 0.30, 0.90], dtype=np.float64), C)
        Ks = np.diag(spec)
        W = 0.95 * np.roll(np.eye(C, dtype=np.float64), 1, axis=0)

        # Build queries
        P_cur, Om_cur, Ph_cur, L_cur = P.copy(), Omega.copy(), Phi.copy(), Length.copy()
        queries = []
        base_pool = [0.04, 0.12, 0.22, 0.08, 0.18, 0.28, 0.06, 0.15, 0.24, 0.10, 0.20, 0.30, 0.14]
        patch_batch_idx = 0
        for q in range(Q):
            lam0 = 0.0 if (q == 0 or not closed_loop) else float(np.float32(base_pool[(q - 1) % len(base_pool)]))
            pb = None
            if q in patch_set:
                m = _patch_batch_size(rng, N, prefer_upper=True)
                # Include several Hubs + beam nodes; at least one batch (in fact all) moves positions along axis e_0!
                n_hub_take = min(len(hub_indices), m, max(1 if m < 4 else 2, m // 4))
                hub_sel = hub_indices[(patch_batch_idx * n_hub_take) % len(hub_indices) :][:n_hub_take]
                if len(hub_sel) < n_hub_take:
                    hub_sel = hub_indices[:n_hub_take]
                rem_need = max(0, m - len(hub_sel))
                if rem_need > 0:
                    band0_pool = np.setdiff1d(np.arange(0, half), hub_sel)
                    other_sel = rng.choice(band0_pool, size=rem_need, replace=False)
                    chosen = np.sort(np.concatenate([hub_sel, other_sel])).astype(np.int32)
                else:
                    chosen = np.sort(hub_sel).astype(np.int32)

                new_P = P_cur[chosen].copy()
                new_Om = Om_cur[chosen].copy()
                new_Ph = Ph_cur[chosen].copy()
                new_L = L_cur[chosen].copy()

                # Move patched nodes across axis & expand lengths so |u^T p| / l stays bounded <= 1.0
                # while significantly changing feedback mode V and global degree!
                sign = 1.0 if (patch_batch_idx % 2 == 0) else -1.0
                new_P[:, 0] = sign * rng.uniform(1.85, 2.25, size=m)
                if Dp > 1:
                    new_P[:, 1] += rng.uniform(-0.35, 0.35, size=m)
                new_Om[:, 0] = sign * rng.uniform(0.6, 1.1, size=m)
                if Dp > 1:
                    new_Om[:, 1] += rng.uniform(-0.35, 0.35, size=m)
                new_Ph = rng.uniform(-1.1, -0.7, size=m)
                new_L = rng.uniform(3.2, 4.2, size=m)

                P_cur[chosen] = new_P
                Om_cur[chosen] = new_Om
                Ph_cur[chosen] = new_Ph
                L_cur[chosen] = new_L
                pb = PatchBatch(chosen, new_P.copy(), new_Om.copy(), new_Ph.copy(), new_L.copy())
                patch_batch_idx += 1

            mean_pat = np.resize(np.array([1.0, 0.6, -0.5, 0.2], dtype=np.float64), C)
            # Slight per-query rotation/scaling keeps every query distinct while preserving strong feedback alignment
            q_scale = 1.0 + 0.08 * math.sin(1.3 * q)
            Xq = (mean_pat[None, :] * q_scale) + rng.normal(scale=0.06, size=(N, C))
            # Placeholder feedback_gain = 1.0 for closed_loop (will be exactly certified via oracle --cert-gain!)
            fg = 1.0 if (q > 0 and closed_loop) else 0.0
            queries.append(QuerySpec(lam0, fg, pb, _as_f32(Xq)))

    elif regime == "R8":
        # Chimera IV: High-effective-dimension incompressible core (70%) + low-rank background (30%) + large C in {48, 64}
        beta = 0.35
        sigma = float(rng.uniform(1.2, 2.4))
        tau = float(rng.uniform(2.0, 3.0))
        gamma_max = float(rng.uniform(0.85, 0.90))
        Gamma = rng.uniform(0.78 * gamma_max, gamma_max, size=N)

        n_core = int(0.70 * N)
        # Isotropic high-dimensional core in all Dp dimensions (e.g. Dp = 12..14)
        P[:n_core] = rng.normal(scale=1.0, size=(n_core, Dp))
        Length[:n_core] = rng.uniform(1.75, 2.35, size=n_core)
        Omega[:n_core] = rng.normal(scale=0.22, size=(n_core, Dp))

        # Smooth low-rank background in top 2 dimensions
        P[n_core:] = rng.normal(scale=0.12, size=(N - n_core, Dp))
        P[n_core:, :2] = rng.normal(scale=1.1, size=(N - n_core, 2))
        Length[n_core:] = rng.uniform(3.6, 5.2, size=N - n_core)
        Omega[n_core:] = rng.normal(scale=0.04, size=(N - n_core, Dp))

        Phi = rng.uniform(-0.30, 0.30, size=N)
        B = rng.normal(scale=0.15, size=(N, C))
        basis = np.column_stack([P[:, 0] * 0.35, P[:, 1] * 0.35, P[:, 2] * 0.35])
        queries = [
            QuerySpec(0.0, 0.0, None, _as_f32(_structured_drive(rng, N, C, q, spatial_basis=basis)))
            for q in range(Q)
        ]

    else:
        raise ValueError(f"Unknown regime: {regime}")

    return {
        "N": N,
        "Dp": Dp,
        "C": C,
        "Q": Q,
        "beta": beta,
        "sigma": sigma,
        "tau": tau,
        "gamma_max": gamma_max,
        "tol": tol,
        "P": P,
        "Omega": Omega,
        "Phi": Phi,
        "Length": Length,
        "Gamma": Gamma,
        "Ks": Ks,
        "W": W,
        "B": B,
        "EnvelopeAxis": axis,
        "queries": queries,
        "cancel_indices": cancel_indices,
        "closed_loop": closed_loop,
        "open_loop": open_loop,
        "patch_queries": patch_queries,
    }


def _anonymize_and_serialize(raw: dict[str, Any], seed: int) -> GeneratedScenario:
    """按 §3.3 施加节点置换、坐标刚体变换、通道正交共轭与全局相位偏移，并序列化为 FP32。"""
    rng = np.random.default_rng(seed ^ 0x5A17C0DE)
    N, Dp, C, Q = raw["N"], raw["Dp"], raw["C"], raw["Q"]

    # 1. Node permutation: new_idx = inv_perm[old_idx], old_idx = perm[new_idx]
    perm = rng.permutation(N)
    inv_perm = np.empty(N, dtype=np.int32)
    inv_perm[perm] = np.arange(N, dtype=np.int32)

    # 2. Coordinate rigid transform: p' = p @ R_p + t_p, omega' = omega @ R_p, u' = u @ R_p
    R_p = _random_orthogonal(rng, Dp)
    t_p = rng.uniform(-3.0, 3.0, size=(1, Dp))

    # 3. Channel orthogonal conjugation: X' = X @ Q_c, B' = B @ Q_c, W' = Q_c^T W Q_c, Ks' = Q_c^T Ks Q_c
    Q_c = _random_orthogonal(rng, C)

    # 4. Global uniform phase shift
    phi_shift = float(rng.uniform(-math.pi, math.pi))

    P = _as_f32(raw["P"][perm] @ R_p + t_p)
    Omega = _as_f32(raw["Omega"][perm] @ R_p)
    Phi = _as_f32(raw["Phi"][perm] + phi_shift)
    Length = _as_f32(raw["Length"][perm])

    gamma_max_f32 = float(np.float32(raw["gamma_max"]))
    Gamma = np.clip(_as_f32(raw["Gamma"][perm]), np.float32(1e-4), np.float32(gamma_max_f32))

    Ks_rot = Q_c.T @ raw["Ks"] @ Q_c
    W_rot = Q_c.T @ raw["W"] @ Q_c
    Ks, W = _normalize_channel_matrices(Ks_rot, W_rot)
    B = _as_f32(raw["B"][perm] @ Q_c)
    EnvelopeAxis = _as_f32(raw["EnvelopeAxis"] @ R_p)
    if float(np.linalg.norm(EnvelopeAxis.astype(np.float64))) < 1e-6:
        EnvelopeAxis = np.ones(Dp, dtype=np.float32)

    # Remap cancellation indices through node permutation
    cancel_new = sorted(int(inv_perm[i]) for i in raw["cancel_indices"])
    # Guarantee B_I == 0 bitwise in float32 on cancellation indices (0 @ Q_c == 0)
    if cancel_new:
        B[cancel_new, :] = np.float32(0.0)

    raw_P_cur = raw["P"].astype(np.float64).copy()
    raw_L_cur = raw["Length"].astype(np.float64).copy()
    anon_P_cur = P.copy()
    anon_L_cur = Length.copy()

    queries_out: list[QuerySpec] = []
    for q_spec in raw["queries"]:
        X_new = _as_f32(q_spec.X.astype(np.float64)[perm] @ Q_c)
        pb_new = None
        if q_spec.patch is not None and len(q_spec.patch.node) > 0:
            old_nodes = q_spec.patch.node
            mapped_nodes = inv_perm[old_nodes]
            order = np.argsort(mapped_nodes)
            new_nodes = mapped_nodes[order].astype(np.int32)
            old_ord = old_nodes[order]

            patch_P_raw = q_spec.patch.P.astype(np.float64)[order]
            patch_Om_raw = q_spec.patch.Omega.astype(np.float64)[order]
            patch_Ph_raw = q_spec.patch.Phi.astype(np.float64)[order]
            patch_L_raw = q_spec.patch.Length.astype(np.float64)[order]

            new_P = _as_f32(patch_P_raw @ R_p + t_p)
            new_Om = _as_f32(patch_Om_raw @ R_p)
            new_Ph = _as_f32(patch_Ph_raw + phi_shift)
            new_L = _as_f32(patch_L_raw)

            # Guarantee bitwise FP32 equality for nodes whose raw P or Length did not change (§3.2/§7.1)
            same_p = np.all(patch_P_raw == raw_P_cur[old_ord], axis=1)
            if np.any(same_p):
                new_P[same_p] = anon_P_cur[new_nodes[same_p]]
            same_l = (patch_L_raw == raw_L_cur[old_ord])
            if np.any(same_l):
                new_L[same_l] = anon_L_cur[new_nodes[same_l]]

            raw_P_cur[old_ord] = patch_P_raw
            raw_L_cur[old_ord] = patch_L_raw
            anon_P_cur[new_nodes] = new_P
            anon_L_cur[new_nodes] = new_L

            pb_new = PatchBatch(new_nodes, new_P, new_Om, new_Ph, new_L)
        queries_out.append(
            QuerySpec(
                stretch_base=float(np.float32(q_spec.stretch_base)),
                feedback_gain=float(np.float32(q_spec.feedback_gain)),
                patch=pb_new,
                X=X_new,
            )
        )

    flags = 0
    if raw["patch_queries"]:
        flags |= 1
    if raw["open_loop"]:
        flags |= 2
    if raw["closed_loop"]:
        flags |= 4

    return GeneratedScenario(
        N=N,
        Dp=Dp,
        C=C,
        Q=Q,
        beta=float(np.float32(raw["beta"])),
        sigma=float(np.float32(raw["sigma"])),
        tau=float(np.float32(raw["tau"])),
        gamma_max=gamma_max_f32,
        tol=float(np.float32(raw["tol"])),
        flags=flags,
        P=P,
        Omega=Omega,
        Phi=Phi,
        Length=Length,
        Gamma=Gamma,
        Ks=Ks,
        W=W,
        B=B,
        EnvelopeAxis=EnvelopeAxis,
        queries=queries_out,
        private_meta={
            "cancel_indices": cancel_new,
            "closed_loop": raw["closed_loop"],
            "open_loop": raw["open_loop"],
            "patch_queries": raw["patch_queries"],
            "seed": seed,
        },
    )


def validate_scenario_f32(s: GeneratedScenario) -> None:
    """严格检查 §3.3 全部序列化后不变量。"""
    assert s.N > 0 and s.Dp > 0 and s.C > 0 and s.Q > 0
    assert math.isfinite(s.beta) and s.beta > 0.0
    assert math.isfinite(s.sigma) and s.sigma >= 0.0
    assert math.isfinite(s.tau) and s.tau > 0.0
    assert math.isfinite(s.gamma_max) and 0.0 < s.gamma_max < 1.0
    assert math.isfinite(s.tol) and s.tol > 0.0
    for arr in (s.P, s.Omega, s.Phi, s.Length, s.Gamma, s.Ks, s.W, s.B, s.EnvelopeAxis):
        assert np.all(np.isfinite(arr)), "Non-finite value in initial medium"
    assert np.all(s.Length > 0.0), "Non-positive Length"
    assert np.all((s.Gamma > 0.0) & (s.Gamma <= s.gamma_max)), "Gamma out of (0, gamma_max]"
    assert np.array_equal(s.Ks, s.Ks.T), "Ks not bitwise symmetric in float32"
    assert float(np.linalg.norm(s.Ks.astype(np.float64), ord=2)) <= 1.0 + 1e-12, "||Ks||_2 > 1"
    assert float(np.linalg.norm(s.W.astype(np.float64), ord=2)) <= 1.0 + 1e-12, "||W||_2 > 1"
    assert float(np.linalg.norm(s.EnvelopeAxis.astype(np.float64))) > 0.0, "Zero EnvelopeAxis"

    assert len(s.queries) == s.Q
    q0 = s.queries[0]
    assert q0.patch is None or len(q0.patch.node) == 0
    assert q0.stretch_base == 0.0 and q0.feedback_gain == 0.0

    for qi, qd in enumerate(s.queries):
        assert math.isfinite(qd.stretch_base) and 0.0 <= qd.stretch_base <= 1.0
        assert math.isfinite(qd.feedback_gain) and qd.feedback_gain >= 0.0
        assert qd.X.shape == (s.N, s.C) and np.all(np.isfinite(qd.X))
        if qd.patch is not None and len(qd.patch.node) > 0:
            nodes = qd.patch.node
            assert nodes.ndim == 1 and np.all(nodes >= 0) and np.all(nodes < s.N)
            assert np.all(nodes[1:] > nodes[:-1]), f"Non-ascending patch nodes on q={qi}"
            for arr in (qd.patch.P, qd.patch.Omega, qd.patch.Phi, qd.patch.Length):
                assert np.all(np.isfinite(arr))
            assert np.all(qd.patch.Length > 0.0)


def write_scenario_bin(s: GeneratedScenario, path: str | Path) -> None:
    """按 protocol.hpp 二进制契约写入 .bin 文件。"""
    validate_scenario_f32(s)
    max_patch = max((len(q.patch.node) if q.patch is not None else 0) for q in s.queries)
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    with p.open("wb") as f:
        f.write(SCENARIO_MAGIC)
        f.write(struct.pack("<I", SCENARIO_VERSION))
        f.write(struct.pack("<5iI", s.N, s.Dp, s.C, s.Q, max_patch, s.flags))
        f.write(struct.pack("<5f", s.beta, s.sigma, s.tau, s.gamma_max, s.tol))
        for arr in (s.P, s.Omega, s.Phi, s.Length, s.Gamma, s.Ks, s.W, s.B, s.EnvelopeAxis):
            f.write(np.ascontiguousarray(arr, dtype="<f4").tobytes())
        for qd in s.queries:
            m = len(qd.patch.node) if qd.patch is not None else 0
            f.write(struct.pack("<2fi", qd.stretch_base, qd.feedback_gain, m))
            if m > 0:
                f.write(np.ascontiguousarray(qd.patch.node, dtype="<i4").tobytes())
                f.write(np.ascontiguousarray(qd.patch.P, dtype="<f4").tobytes())
                f.write(np.ascontiguousarray(qd.patch.Omega, dtype="<f4").tobytes())
                f.write(np.ascontiguousarray(qd.patch.Phi, dtype="<f4").tobytes())
                f.write(np.ascontiguousarray(qd.patch.Length, dtype="<f4").tobytes())
            f.write(np.ascontiguousarray(qd.X, dtype="<f4").tobytes())


def ensure_oracle_fp64(root: str | Path = common._PROBLEM_ROOT) -> str:
    return common._ensure_cached_engine_binary(
        "oracle_fp64",
        "engine/oracle_fp64.cpp",
        ["engine/protocol.hpp"],
        openmp=True,
        root=Path(root),
    )


def _run_oracle_subprocess(
    cmd: list[str],
    *,
    threads: int,
    timeout_s: float = 3600.0,
    check: bool = False,
) -> subprocess.CompletedProcess[str]:
    """安全调用 oracle_fp64：强制 PASSIVE OpenMP 等待、低于正常优先级与独立无窗口进程，防宿主机卡死。"""
    env = os.environ.copy()
    env["OMP_NUM_THREADS"] = str(max(1, int(threads)))
    env["OMP_WAIT_POLICY"] = "PASSIVE"
    env["OMP_DYNAMIC"] = "FALSE"
    env["OMP_MAX_ACTIVE_LEVELS"] = "1"
    env["OMP_PROC_BIND"] = "FALSE"
    kwargs: dict[str, Any] = {
        "capture_output": True,
        "text": True,
        "encoding": "utf-8",
        "env": env,
        "timeout": float(timeout_s),
        "check": check,
    }
    if os.name == "nt":
        kwargs["creationflags"] = (
            getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0x00004000)
            | getattr(subprocess, "CREATE_NO_WINDOW", 0x08000000)
        )
    return subprocess.run(cmd, **kwargs)


def calibrate_closed_loop_gains(
    s: GeneratedScenario,
    *,
    threads: int = common.DEFAULT_THREADS,
    target_c: float = 0.92,
    root: Path = common._PROBLEM_ROOT,
) -> dict[str, Any]:
    """用 oracle_fp64 --cert-gain 对已序列化的 FP32 场景计算严格认证的闭环增益 kappa（确保 c <= 0.95）。"""
    oracle_exe = ensure_oracle_fp64(root)
    tmp_root = str(common.writable_temp_root(root))
    with tempfile.TemporaryDirectory(prefix="afb_fmmq_gain_", dir=tmp_root, ignore_cleanup_errors=True) as td:
        tmp_bin = Path(td) / "cand.bin"
        write_scenario_bin(s, tmp_bin)
        proc = _run_oracle_subprocess(
            [oracle_exe, "--cert-gain", "--scenario", str(tmp_bin), "--threads", str(int(threads))],
            threads=threads,
            check=True,
        )
        info = json.loads(proc.stdout.strip().splitlines()[-1])

    diag = []
    for q_info in info["queries"]:
        qi = int(q_info["q"])
        qd = s.queries[qi]
        if qd.feedback_gain > 0.0:
            lz_max = float(q_info["L_Z_max"])
            sx = float(q_info["S_X"])
            # Floor slightly in FP32 so FP64 evaluation of FP32 gain strictly stays <= target_c <= 0.95
            gain_f64 = target_c * sx / lz_max if lz_max > 0.0 else 0.0
            gain_f32 = float(np.float32(gain_f64))
            while lz_max > 0.0 and (gain_f32 * lz_max / sx) > 0.945:
                gain_f32 = float(np.nextafter(np.float32(gain_f32), np.float32(0.0)))
            qd.feedback_gain = gain_f32
            q_info["assigned_gain"] = gain_f32
            q_info["certified_c"] = gain_f32 * lz_max / sx if lz_max > 0.0 else 0.0
        diag.append(q_info)
    return {"N": s.N, "queries": diag}


def solve_and_verify_scenario(
    s: GeneratedScenario,
    bin_path: str | Path,
    ref_path: str | Path,
    *,
    regime: str,
    threads: int = common.DEFAULT_THREADS,
    mem_budget_mb: int = 384,
    verify_gates: bool = True,
    root: Path = common._PROBLEM_ROOT,
) -> dict[str, Any]:
    """写入 .bin、运行 oracle_fp64 求解认证真值 .ref.bin，并按 §3.4 执行配对机制验收。"""
    oracle_exe = ensure_oracle_fp64(root)
    write_scenario_bin(s, bin_path)

    # 1. Solve certified FP64 ground truth
    proc_solve = _run_oracle_subprocess(
        [
            oracle_exe,
            "--solve",
            "--scenario", str(Path(bin_path).resolve()),
            "--out", str(Path(ref_path).resolve()),
            "--threads", str(int(threads)),
            "--mem-budget-mb", str(int(mem_budget_mb)),
        ],
        threads=threads,
    )
    if proc_solve.returncode != 0:
        raise RuntimeError(f"oracle_fp64 --solve failed:\n{proc_solve.stdout}\n{proc_solve.stderr}")
    solve_report = json.loads(proc_solve.stdout.strip().splitlines()[-1])

    gates_report: dict[str, Any] | None = None
    if verify_gates:
        r_min = 0.05 if regime == "R6" else 0.20
        tmp_root = str(common.writable_temp_root(root))
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_vg_", dir=tmp_root, ignore_cleanup_errors=True) as td:
            cmd = [
                oracle_exe,
                "--verify-gates",
                "--scenario", str(Path(bin_path).resolve()),
                "--ref", str(Path(ref_path).resolve()),
                "--threads", str(int(threads)),
                "--mem-budget-mb", str(int(mem_budget_mb)),
                "--r-min", f"{r_min:.4f}",
            ]
            canc = s.private_meta.get("cancel_indices") or []
            if canc:
                cfile = Path(td) / "cancel_idx.txt"
                cfile.write_text(" ".join(str(i) for i in canc) + "\n", encoding="utf-8")
                cmd.extend(["--cancel-indices", str(cfile)])
            proc_vg = _run_oracle_subprocess(cmd, threads=threads)
            raw_out = proc_vg.stdout.strip()
            if not raw_out:
                raise RuntimeError(f"oracle_fp64 --verify-gates empty output:\n{proc_vg.stderr}")
            gates_report = json.loads(raw_out.splitlines()[-1])

    return {
        "solve": solve_report,
        "gates": gates_report,
        "bin_sha256": common.digest_file(bin_path),
        "ref_sha256": common.digest_file(ref_path),
    }


def generate_slot(
    *,
    regime: str,
    tier: str,
    N: int,
    Dp: int,
    C: int,
    Q: int,
    tol: float,
    seed: int,
    enable_patches: bool = False,
    num_patches: int = 3,
    patch_indices_override: list[int] | None = None,
    open_loop: bool = False,
    closed_loop: bool = False,
    threads: int = common.DEFAULT_THREADS,
    root: Path = common._PROBLEM_ROOT,
) -> tuple[GeneratedScenario, dict[str, Any] | None]:
    """构造、匿名化并在闭环槽位精确标定收缩认证增益 kappa。"""
    raw = _construct_raw_regime(
        regime=regime,
        tier=tier,
        N=N,
        Dp=Dp,
        C=C,
        Q=Q,
        tol=tol,
        seed=seed,
        enable_patches=enable_patches,
        num_patches=num_patches,
        patch_indices_override=patch_indices_override,
        open_loop=open_loop,
        closed_loop=closed_loop,
    )
    scen = _anonymize_and_serialize(raw, seed)
    gain_diag = None
    if closed_loop:
        gain_diag = calibrate_closed_loop_gains(scen, threads=threads, target_c=0.92, root=root)
        scen.private_meta["gain_diag"] = gain_diag
    validate_scenario_f32(scen)
    return scen, gain_diag
