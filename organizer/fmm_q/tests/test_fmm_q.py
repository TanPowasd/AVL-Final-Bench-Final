# -*- coding: utf-8 -*-
"""《FMM?》（fmm_q）综合回归测试套件：数学一致性、闭环证书、协议对齐、故障路径、求解器与纯净导出。"""
from __future__ import annotations

import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "engine"))
sys.path.insert(0, str(ROOT / "scripts"))

import common  # noqa: E402
import generator  # noqa: E402
import metric  # noqa: E402
import pack_contestant as fmm_pack  # noqa: E402
import runner  # noqa: E402


def _numpy_exact_kernels(P, Omega, Phi, Length, beta, u, lam):
    P = np.asarray(P, dtype=np.float64)
    Omega = np.asarray(Omega, dtype=np.float64)
    Phi = np.asarray(Phi, dtype=np.float64)
    Length = np.asarray(Length, dtype=np.float64)
    u = np.asarray(u, dtype=np.float64)
    u = u / np.linalg.norm(u)
    N = len(P)
    delta = P[None, :, :] - P[:, None, :]
    d2 = np.sum(delta ** 2, axis=2)
    b = (delta @ u) ** 2
    scale = Length[:, None] ** 2 + Length[None, :] ** 2
    a = np.exp(-(d2 + lam * b) / scale)
    np.fill_diagonal(a, 0.0)
    s = beta + np.sum(a, axis=1)
    inv_sq = 1.0 / np.sqrt(s)
    amp = a * (inv_sq[:, None] * inv_sq[None, :])
    dphi = Phi[:, None] - Phi[None, :]
    wc = np.sum(Omega[:, None, :] * delta, axis=2)
    ws = 0.5 * np.sum((Omega[:, None, :] + Omega[None, :, :]) * delta, axis=2)
    C_mat = amp * np.cos(wc + dphi)
    S_mat = amp * np.sin(ws + dphi)
    return s, C_mat, S_mat


def _numpy_solve_fixed(P, Omega, Phi, Length, Gamma, Ks, W, B, u, beta, sigma, tau, X, lam):
    s, C_mat, S_mat = _numpy_exact_kernels(P, Omega, Phi, Length, beta, u, lam)
    N, C = X.shape
    X = np.asarray(X, dtype=np.float64)
    B = np.asarray(B, dtype=np.float64)
    Ks = np.asarray(Ks, dtype=np.float64)
    W = np.asarray(W, dtype=np.float64)
    Gamma = np.asarray(Gamma, dtype=np.float64)
    row_sq = np.sum(X ** 2, axis=1)
    G = Gamma * (0.25 + 0.75 * row_sq / (C + row_sq))
    evals, Q = np.linalg.eigh(Ks)
    inv_L = np.linalg.inv(np.eye(N)[None, :, :] + (sigma * evals)[:, None, None] * S_mat[None, :, :])

    Z = X.copy()
    for _ in range(400):
        rhs = X + G[:, None] * tau * np.tanh((C_mat @ Z @ W.T + B) / tau)
        Z = np.einsum("cij,jc->ic", inv_L, rhs @ Q) @ Q.T
        res = Z + sigma * (S_mat @ Z @ Ks) - (X + G[:, None] * tau * np.tanh((C_mat @ Z @ W.T + B) / tau))
        if np.linalg.norm(res) <= 1e-13 * max(1.0, np.linalg.norm(Z - X)):
            return Z
    raise RuntimeError("NumPy reference solve did not converge")


def _load_ref_bin(path: Path) -> tuple[int, int, int, np.ndarray]:
    data = path.read_bytes()
    assert data[:8] == b"FMMQREF1"
    ver, N, C, Q = struct.unpack_from("<I3i", data, 8)
    assert ver == 1
    # Each QueryCert has 9 doubles + 4 int32s = 72 + 16 = 88 bytes
    off = 8 + 16 + Q * 88
    z_star = np.frombuffer(data, dtype="<f8", offset=off).reshape(Q, N, C).copy()
    return N, C, Q, z_star


class TestMetricAndScoring(unittest.TestCase):
    def test_four_accuracy_gates_and_boundaries(self):
        rng = np.random.default_rng(42)
        N, C = 200, 8
        X = rng.normal(size=(N, C))
        Z_star = X + rng.normal(scale=1.0, size=(N, C))
        tol = 1e-3

        # Exact match passes all four gates
        ev = metric.evaluate_query_errors(Z_star, Z_star, X, tol)
        self.assertTrue(ev["passed"])
        self.assertEqual(ev["global_rel"], 0.0)

        # NaN fails finite gate
        Z_nan = Z_star.copy()
        Z_nan[5, 2] = float("nan")
        ev_nan = metric.evaluate_query_errors(Z_nan, Z_star, X, tol)
        self.assertFalse(ev_nan["passed"])
        self.assertFalse(ev_nan["finite_ok"])

        # Inf fails finite gate
        Z_inf = Z_star.copy()
        Z_inf[0, 0] = float("inf")
        self.assertFalse(metric.evaluate_query_errors(Z_inf, Z_star, X, tol)["passed"])

        # Single node spike > 10 * tol fails max gate even though global_rel << tol and p99 << 3.5*tol
        rms_delta = float(np.linalg.norm(Z_star - X)) / math.sqrt(N)
        Z_spike = Z_star.copy()
        Z_spike[0, 0] += 10.5 * tol * rms_delta
        ev_sp = metric.evaluate_query_errors(Z_spike, Z_star, X, tol)
        self.assertTrue(ev_sp["global_ok"])
        self.assertTrue(ev_sp["p99_ok"])
        self.assertFalse(ev_sp["max_ok"])
        self.assertFalse(ev_sp["passed"])

        # 3% of nodes at 4.0 * tol fails p99 gate even though max < 10*tol and global < tol
        Z_p99 = Z_star.copy()
        Z_p99[:6, 0] += 4.0 * tol * rms_delta
        ev_p99 = metric.evaluate_query_errors(Z_p99, Z_star, X, tol)
        self.assertTrue(ev_p99["global_ok"])
        self.assertFalse(ev_p99["p99_ok"])
        self.assertTrue(ev_p99["max_ok"])
        self.assertFalse(ev_p99["passed"])

    def test_speedup_scoring_curve(self):
        # DESIGN.md §6.2 reference points for c_k = 22, p = 0.58: r=1 -> ~14.3, r=22 -> 50.0, r=128 -> ~73.5
        r1, s1 = metric.scene_score(True, 10.0, 10.0, 22.0)
        self.assertAlmostEqual(r1, 1.0, places=6)
        self.assertAlmostEqual(s1, 14.3, delta=0.15)

        r2, s2 = metric.scene_score(True, 22.0, 1.0, 22.0)
        self.assertAlmostEqual(r2, 22.0, places=6)
        self.assertAlmostEqual(s2, 50.0, places=6)

        r3, s3 = metric.scene_score(True, 128.0, 1.0, 22.0)
        self.assertAlmostEqual(r3, 128.0, places=6)
        self.assertAlmostEqual(s3, 73.5, delta=0.15)

        # Failed scene scores 0
        self.assertEqual(metric.scene_score(False, 100.0, 0.1, 22.0), (0.0, 0.0))

        # Time floor 1e-4 s prevents division by zero
        r_fl, _ = metric.scene_score(True, 1.0, 0.0, 22.0)
        self.assertAlmostEqual(r_fl, 1e4, places=4)


class TestOracleMathAndProtocol(unittest.TestCase):
    def test_oracle_matches_independent_numpy_across_all_query_modes(self):
        """独立 NumPy 精确求解器与 C++ oracle_fp64 逐查询交叉验证（含累积补丁、开环形变与闭环反馈）。"""
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_t1_", ignore_cleanup_errors=True) as td:
            td_p = Path(td)
            # Test R7 closed-loop + local patches at small N=96
            scen, _ = generator.generate_slot(
                regime="R7",
                tier="T",
                N=96,
                Dp=4,
                C=8,
                Q=4,
                tol=1e-3,
                seed=99101,
                enable_patches=True,
                patch_indices_override=[1, 3],
                open_loop=False,
                closed_loop=True,
                threads=4,
                root=ROOT,
            )
            bin_p = td_p / "r7_small.bin"
            ref_p = td_p / "r7_small.ref.bin"
            res = generator.solve_and_verify_scenario(
                scen, bin_p, ref_p, regime="R7", threads=4, verify_gates=True, root=ROOT
            )
            self.assertEqual(res["solve"]["status"], "ok")
            _, _, _, z_oracle = _load_ref_bin(ref_p)

            # Reconstruct exact cumulative medium in Python/NumPy and verify every query residual & fixed point!
            P = scen.P.astype(np.float64).copy()
            Om = scen.Omega.astype(np.float64).copy()
            Ph = scen.Phi.astype(np.float64).copy()
            L = scen.Length.astype(np.float64).copy()
            u = scen.EnvelopeAxis.astype(np.float64)
            u = u / np.linalg.norm(u)
            Ks = scen.Ks.astype(np.float64)
            W = scen.W.astype(np.float64)
            B = scen.B.astype(np.float64)
            G_vec = scen.Gamma.astype(np.float64)

            for q, qd in enumerate(scen.queries):
                if qd.patch is not None and len(qd.patch.node) > 0:
                    idx = qd.patch.node
                    P[idx] = qd.patch.P.astype(np.float64)
                    Om[idx] = qd.patch.Omega.astype(np.float64)
                    Ph[idx] = qd.patch.Phi.astype(np.float64)
                    L[idx] = qd.patch.Length.astype(np.float64)
                cert = res["solve"]["certs"][q]
                lam_star = float(cert["lambda_star"])
                X = qd.X.astype(np.float64)
                z_np = _numpy_solve_fixed(
                    P, Om, Ph, L, G_vec, Ks, W, B, u,
                    float(scen.beta), float(scen.sigma), float(scen.tau), X, lam_star
                )
                diff = float(np.linalg.norm(z_oracle[q] - z_np))
                resp = float(np.linalg.norm(z_np - X))
                self.assertLess(diff / max(resp, 1e-12), 1e-10, f"Oracle vs NumPy mismatch on query {q}")

                # Independently verify closed-loop equation lambda* = f(Z*)
                if qd.feedback_gain > 0.0:
                    r_proj = P @ u
                    r_proj = r_proj - np.mean(r_proj)
                    V = r_proj[:, None] * (X @ Ks)
                    V_hat = V / np.linalg.norm(V)
                    S_X = max(1.0, float(np.linalg.norm(X)))
                    f_val = min(1.0, float(qd.stretch_base) + float(qd.feedback_gain) * abs(float(np.sum(V_hat * (z_oracle[q] - X)))) / S_X)
                    self.assertAlmostEqual(lam_star, f_val, delta=1e-10)

    def test_alignment_stdout_isolation_and_patch_boundaries(self):
        """验证 count=0,1,15,16,17 跨 64B 边界对齐、X/Z_out 不重叠及 stdout/静态构造器隔离。"""
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_t2_", ignore_cleanup_errors=True) as td:
            td_p = Path(td)
            # Build a custom scenario with patch counts 0, 1, 15, 16, 17 (16 int32s == 64 bytes boundary!)
            scen, _ = generator.generate_slot(
                regime="R1", tier="T", N=64, Dp=5, C=8, Q=5, tol=1e-3, seed=5555,
                enable_patches=False, threads=2, root=ROOT,
            )
            rng = np.random.default_rng(777)
            for qi, m in enumerate((0, 1, 15, 16, 17)):
                if m == 0:
                    scen.queries[qi].patch = None
                else:
                    nodes = np.sort(rng.choice(64, size=m, replace=False)).astype(np.int32)
                    scen.queries[qi].patch = generator.PatchBatch(
                        node=nodes,
                        P=rng.normal(size=(m, 5)).astype(np.float32),
                        Omega=rng.normal(scale=0.2, size=(m, 5)).astype(np.float32),
                        Phi=rng.uniform(-1.0, 1.0, size=m).astype(np.float32),
                        Length=rng.uniform(0.5, 1.5, size=m).astype(np.float32),
                    )
            bin_p = td_p / "align.bin"
            generator.write_scenario_bin(scen, bin_p)

            probe_cpp = td_p / "align_probe.cpp"
            probe_cpp.write_text(
                r"""
#include "fmm_q.hpp"
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <stdexcept>

struct StaticChatter {
    StaticChatter() {
        std::printf("NOISY STDOUT FROM STATIC CTOR\n");
        std::cout << "NOISY COUT FROM STATIC CTOR\n" << std::flush;
    }
} g_chatter;

static void check64(const void* p, const char* name) {
    if (!p || (reinterpret_cast<uintptr_t>(p) % 64) != 0) {
        throw std::runtime_error(std::string("Unaligned or null: ") + name);
    }
}

class ProbeSolver final : public fmm_q::Solver {
public:
    ProbeSolver(const fmm_q::MediumView& m) : N_(m.N), C_(m.C) {
        check64(m.P, "P"); check64(m.Omega, "Omega"); check64(m.Phi, "Phi");
        check64(m.Length, "Length"); check64(m.Gamma, "Gamma");
        check64(m.Ks, "Ks"); check64(m.W, "W"); check64(m.B, "B");
        check64(m.EnvelopeAxis, "EnvelopeAxis");
        std::cout << "create_solver noisy stdout\n" << std::flush;
    }
    void solve(const fmm_q::PatchView& patch, float, float, const float* X, float* Z_out) override {
        check64(X, "X");
        check64(Z_out, "Z_out");
        const uintptr_t xb = reinterpret_cast<uintptr_t>(X);
        const uintptr_t zb = reinterpret_cast<uintptr_t>(Z_out);
        const uintptr_t bytes = static_cast<uintptr_t>(N_) * C_ * sizeof(float);
        if (!(xb + bytes <= zb || zb + bytes <= xb)) {
            throw std::runtime_error("X and Z_out overlap");
        }
        if (patch.count == 0) {
            if (patch.node || patch.P || patch.Omega || patch.Phi || patch.Length) {
                throw std::runtime_error("Non-null pointer on empty patch");
            }
        } else {
            check64(patch.node, "patch.node");
            check64(patch.P, "patch.P");
            check64(patch.Omega, "patch.Omega");
            check64(patch.Phi, "patch.Phi");
            check64(patch.Length, "patch.Length");
        }
        std::printf("solve noisy printf count=%d\n", patch.count);
        for (int i = 0; i < N_ * C_; ++i) Z_out[i] = X[i];
    }
    int32_t N_, C_;
};

namespace fmm_q {
std::unique_ptr<Solver> create_solver(const MediumView& m, float, int32_t, int32_t) {
    return std::make_unique<ProbeSolver>(m);
}
}
""",
                encoding="utf-8",
            )
            comp = common.compile_submission(probe_cpp, td_p, ROOT, use_sandbox_wrap=False)
            self.assertTrue(comp.ok, comp.log)
            res = runner.run_single_scene(comp.exe_path, bin_p, threads=2, time_limit_s=10.0, pin_cores=False, root=ROOT)
            self.assertEqual(res["verdict"], "RUN", res)
            self.assertEqual(res["queries_completed"], 5)
            self.assertIn("NOISY STDOUT", res.get("diag_log", ""))

    def test_fault_paths_hello_tle_mle_wa_re_ce(self):
        """验证 HELLO_TLE、TLE、MLE、WA(NaN)、RE 与 CE 六类故障路径。"""
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_t3_", ignore_cleanup_errors=True) as td:
            td_p = Path(td)
            scen, _ = generator.generate_slot(
                regime="R2", tier="T", N=64, Dp=4, C=8, Q=2, tol=1e-3, seed=6666, threads=2, root=ROOT
            )
            bin_p = td_p / "tiny.bin"
            ref_p = td_p / "tiny.ref.bin"
            generator.solve_and_verify_scenario(scen, bin_p, ref_p, regime="R2", threads=2, verify_gates=False, root=ROOT)

            # 1. HELLO_TLE (slow static constructor > hello_ms)
            hello_cpp = td_p / "slow_hello.cpp"
            hello_cpp.write_text(
                """
#include "fmm_q.hpp"
#include <chrono>
#include <thread>
struct SlowInit { SlowInit() { std::this_thread::sleep_for(std::chrono::milliseconds(700)); } } g_slow;
struct S : fmm_q::Solver { void solve(const fmm_q::PatchView&, float, float, const float*, float*) override {} };
namespace fmm_q { std::unique_ptr<Solver> create_solver(const MediumView&, float, int32_t, int32_t) { return std::make_unique<S>(); } }
""",
                encoding="utf-8",
            )
            c1 = common.compile_submission(hello_cpp, td_p / "b1", ROOT, use_sandbox_wrap=False)
            self.assertTrue(c1.ok, c1.log)
            r1 = runner.run_single_scene(c1.exe_path, bin_p, ref_path=ref_p, hello_ms=150.0, time_limit_s=5.0, pin_cores=False, root=ROOT)
            self.assertEqual(r1["verdict"], "HELLO_TLE", r1)

            # 2. Scene TLE
            tle_cpp = td_p / "tle.cpp"
            tle_cpp.write_text(
                """
#include "fmm_q.hpp"
#include <chrono>
#include <thread>
struct S : fmm_q::Solver {
    void solve(const fmm_q::PatchView&, float, float, const float*, float*) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    }
};
namespace fmm_q { std::unique_ptr<Solver> create_solver(const MediumView&, float, int32_t, int32_t) { return std::make_unique<S>(); } }
""",
                encoding="utf-8",
            )
            c2 = common.compile_submission(tle_cpp, td_p / "b2", ROOT, use_sandbox_wrap=False)
            self.assertTrue(c2.ok, c2.log)
            r2 = runner.run_single_scene(c2.exe_path, bin_p, ref_path=ref_p, time_limit_s=0.4, pin_cores=False, root=ROOT)
            self.assertEqual(r2["verdict"], "TLE", r2)

            # 3. MLE (allocate & touch 120 MiB under 64 MiB limit)
            mle_cpp = td_p / "mle.cpp"
            mle_cpp.write_text(
                """
#include "fmm_q.hpp"
#include <cstdint>
#include <vector>
struct S : fmm_q::Solver {
    std::vector<uint8_t> hog;
    S() : hog(140ull * 1024 * 1024, 1) {}
    void solve(const fmm_q::PatchView&, float, float, const float* X, float* Z) override {
        for (size_t i = 0; i < hog.size(); i += 4096) hog[i] ^= 1;
        Z[0] = X[0] + hog[0];
    }
};
namespace fmm_q { std::unique_ptr<Solver> create_solver(const MediumView&, float, int32_t, int32_t) { return std::make_unique<S>(); } }
""",
                encoding="utf-8",
            )
            c3 = common.compile_submission(mle_cpp, td_p / "b3", ROOT, use_sandbox_wrap=False)
            self.assertTrue(c3.ok, c3.log)
            r3 = runner.run_single_scene(c3.exe_path, bin_p, ref_path=ref_p, mem_limit_mb=64, time_limit_s=10.0, pin_cores=False, root=ROOT)
            self.assertEqual(r3["verdict"], "MLE", r3)

            # 4. WA (NaN output)
            nan_cpp = td_p / "nan.cpp"
            nan_cpp.write_text(
                """
#include "fmm_q.hpp"
#include <limits>
struct S : fmm_q::Solver {
    int n, c;
    S(int nn, int cc) : n(nn), c(cc) {}
    void solve(const fmm_q::PatchView&, float, float, const float*, float* Z) override {
        for (int i = 0; i < n * c; ++i) Z[i] = std::numeric_limits<float>::quiet_NaN();
    }
};
namespace fmm_q { std::unique_ptr<Solver> create_solver(const MediumView& m, float, int32_t, int32_t) { return std::make_unique<S>(m.N, m.C); } }
""",
                encoding="utf-8",
            )
            c4 = common.compile_submission(nan_cpp, td_p / "b4", ROOT, use_sandbox_wrap=False)
            self.assertTrue(c4.ok, c4.log)
            r4 = runner.run_single_scene(c4.exe_path, bin_p, ref_path=ref_p, time_limit_s=10.0, pin_cores=False, root=ROOT)
            self.assertEqual(r4["verdict"], "WA", r4)

            # 5. RE (exception thrown)
            re_cpp = td_p / "re.cpp"
            re_cpp.write_text(
                """
#include "fmm_q.hpp"
#include <stdexcept>
struct S : fmm_q::Solver {
    void solve(const fmm_q::PatchView&, float, float, const float*, float*) override { throw std::runtime_error("boom"); }
};
namespace fmm_q { std::unique_ptr<Solver> create_solver(const MediumView&, float, int32_t, int32_t) { return std::make_unique<S>(); } }
""",
                encoding="utf-8",
            )
            c5 = common.compile_submission(re_cpp, td_p / "b5", ROOT, use_sandbox_wrap=False)
            self.assertTrue(c5.ok, c5.log)
            r5 = runner.run_single_scene(c5.exe_path, bin_p, ref_path=ref_p, time_limit_s=10.0, pin_cores=False, root=ROOT)
            self.assertEqual(r5["verdict"], "RE", r5)

            # 6. CE (syntax error)
            ce_cpp = td_p / "ce.cpp"
            ce_cpp.write_text("this is not valid c++ code $$$;", encoding="utf-8")
            ev_ce = runner.evaluate_suite(
                ce_cpp,
                [{"id": "t", "scenario_path": str(bin_p), "ref_path": str(ref_p)}],
                threads=2, use_sandbox_wrap=False, root=ROOT,
            )
            self.assertEqual(ev_ce["status"], "CE")


class TestSolversEndToEnd(unittest.TestCase):
    def test_all_solvers_pass_closed_loop_and_static_scenes(self):
        """验证 starter、imex_cgnr_omp、ref_exact 与 ref_strong 均通过静态、补丁、开环与闭环场景。"""
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_t4_", ignore_cleanup_errors=True) as td:
            td_p = Path(td)
            scenes = []
            for sid, reg, kwargs in (
                ("s_static", "R2", {"N": 192, "Dp": 6, "C": 8, "Q": 2, "tol": 1e-3, "seed": 1101}),
                ("s_open", "R5", {"N": 192, "Dp": 6, "C": 8, "Q": 3, "tol": 2e-3, "seed": 1102, "open_loop": True}),
                ("s_closed", "R7", {"N": 192, "Dp": 6, "C": 8, "Q": 3, "tol": 1e-3, "seed": 1103, "enable_patches": True, "patch_indices_override": [1], "closed_loop": True}),
            ):
                scen, _ = generator.generate_slot(regime=reg, tier="T", threads=4, root=ROOT, **kwargs)
                bp = td_p / f"{sid}.bin"
                rp = td_p / f"{sid}.ref.bin"
                generator.solve_and_verify_scenario(scen, bp, rp, regime=reg, threads=4, verify_gates=False, root=ROOT)
                scenes.append({"id": sid, "regime": reg, "scenario_path": str(bp), "ref_path": str(rp)})

            for rel in (
                "agents/starter.cpp",
                "agents/baselines/imex_cgnr_omp.cpp",
                "agents/reference/ref_exact.cpp",
                "agents/reference/ref_strong.cpp",
            ):
                src = ROOT / rel
                rep = runner.evaluate_suite(
                    src, scenes, threads=4, time_limit_s=30.0, pin_cores=False, use_sandbox_wrap=False, root=ROOT
                )
                self.assertEqual(
                    rep["pass_count"], len(scenes),
                    f"{rel} failed scenes: {json.dumps(rep['scenes'], ensure_ascii=False)}"
                )


class TestPackAndPurity(unittest.TestCase):
    def test_contestant_export_purity_and_spar_list(self):
        """验证白名单导出零剧透、无私有文件泄露，且导出区内 spar.py --list 与 policy 边界守卫正常。"""
        with tempfile.TemporaryDirectory(prefix="afb_fmmq_pack_", ignore_cleanup_errors=True) as td:
            dest = Path(td) / "fmm_q_kit"
            out = fmm_pack.export_kit(dest, root=ROOT, make_zip=False, force=True, skip_large_data=True)
            self.assertEqual(out, dest.resolve())

            # Essential public files exist
            for rel in (
                "README.md",
                "config/format.json",
                "config/workspace.json",
                "manifest.json",
                "data/include/fmm_q.hpp",
                "agents/starter.cpp",
                "agents/baselines/imex_cgnr_omp.cpp",
                "scripts/spar.py",
                "engine/driver.cpp",
                "engine/host_runner.cpp",
                "engine/protocol.hpp",
            ):
                self.assertTrue((dest / rel).is_file(), f"Missing exported file: {rel}")

            # Private files must NEVER exist
            for forbidden in (
                "engine/generator.py",
                "engine/oracle_fp64.cpp",
                "agents/reference",
                "data/official",
                "config/scoring_v2.json",
                "config/calibration.json",
                "scripts/score.py",
                "scripts/build_official.py",
                "scripts/calibrate_machine.py",
            ):
                self.assertFalse((dest / forbidden).exists(), f"Private asset leaked into kit: {forbidden}")

            # Run spar.py --list inside exported kit
            proc = subprocess.run(
                [sys.executable, "-X", "utf8", "scripts/spar.py", "--list"],
                cwd=dest,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
            self.assertEqual(proc.returncode, 0, proc.stderr)
            self.assertIn("specimen_1", proc.stdout)

            # Policy guard rejects --unrestricted in contestant workspace
            proc_bad = subprocess.run(
                [sys.executable, "-X", "utf8", "scripts/spar.py", "--list", "--unrestricted"],
                cwd=dest,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
            self.assertNotEqual(proc_bad.returncode, 0)

    def test_final_roster_discovery_and_score_schema(self):
        """验证 Final/organizer/promote_problem.py 正确识别 fmm_q 类别与后缀，且 score.py 产出兼容榜单结构。"""
        import score as fmm_score  # noqa: E402

        # Verify score.py builds Final/score_all.py-compatible leaderboard payload
        dummy_rep = {
            "problem": "fmm_q",
            "title": "FMM?",
            "submission": "candidate",
            "submission_sha256": "0" * 64,
            "status": "AC",
            "score": 62.5,
            "max_score": 100.0,
            "pass_count": 24,
            "total_slots": 24,
            "geomean_speedup_passed": 42.0,
            "max_speedup_passed": 500.0,
            "regime_scores": {"R1": 80.0},
        }
        payload = fmm_score.build_leaderboard_payload(
            [dummy_rep],
            official=True,
            profile_cfg={"profile_revision": "test-rev"},
            profile_sha="a" * 64,
            threads=8,
            time_limit_s=90.0,
            mem_limit_mb=1024,
            calib={"hardware": {"cpu_name": "test"}},
        )
        self.assertTrue(payload["official"])
        self.assertEqual(payload["scoring_version"], "fmm_q_v2")
        self.assertEqual(payload["profile_revision"], "test-rev")
        self.assertEqual(payload["profile_sha256"], "a" * 64)
        self.assertEqual(len(payload["leaderboard"]), 1)
        self.assertEqual(payload["leaderboard"][0]["submission"], "candidate")

        # Locate Final/organizer/promote_problem.py from either reserve pool or Final/organizer
        promote = None
        for cand in (
            ROOT.parent.parent / "Final" / "organizer" / "promote_problem.py",
            ROOT.parent / "promote_problem.py",
        ):
            if cand.is_file():
                promote = cand
                break
        if promote is None:
            self.skipTest("Final/organizer/promote_problem.py not present")
        proc = subprocess.run(
            [sys.executable, "-X", "utf8", str(promote), "--list"],
            cwd=promote.parent.parent.parent,
            capture_output=True,
            text=True,
            encoding="utf-8",
        )
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertRegex(proc.stdout, r"\[(已入选|备选)\]\s+fmm_q\s+cpp\s+\.cpp")


if __name__ == "__main__":
    unittest.main()
