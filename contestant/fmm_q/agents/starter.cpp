// 《FMM?》起步模板（agents/starter.cpp）
// 清晰展示接口契约：拷贝介质、归一化 EnvelopeAxis、累积应用 PatchView、
// 外层 IMEX 严格压缩迭代 + K_s 特征分解解耦内层 CGNR + 闭环括区间求根。
// 选手可在此基础上设计更快的几何/代数近似、局部增量更新与全局参数复用算法。

#include "fmm_q.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

// C x C 对称矩阵 Jacobi 特征分解（FP64，C <= 64 开销极小）
void sym_eigen_jacobi(int32_t C, const std::vector<double>& A_in,
                      std::vector<double>& evals, std::vector<double>& evecs) {
    std::vector<double> A = A_in;
    evecs.assign(static_cast<size_t>(C) * C, 0.0);
    for (int32_t i = 0; i < C; ++i) evecs[static_cast<size_t>(i) * C + i] = 1.0;

    for (int sweep = 0; sweep < 80; ++sweep) {
        double max_off = 0.0;
        for (int32_t p = 0; p < C; ++p)
            for (int32_t q = p + 1; q < C; ++q)
                max_off = std::max(max_off, std::abs(A[static_cast<size_t>(p) * C + q]));
        if (max_off <= 1e-14) break;

        for (int32_t p = 0; p < C; ++p) {
            for (int32_t q = p + 1; q < C; ++q) {
                double apq = A[static_cast<size_t>(p) * C + q];
                if (std::abs(apq) <= 1e-15) continue;
                double app = A[static_cast<size_t>(p) * C + p];
                double aqq = A[static_cast<size_t>(q) * C + q];
                double tau = (aqq - app) / (2.0 * apq);
                double t = (tau >= 0.0)
                    ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                    : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
                double c = 1.0 / std::sqrt(1.0 + t * t);
                double s = t * c;

                A[static_cast<size_t>(p) * C + p] = app - t * apq;
                A[static_cast<size_t>(q) * C + q] = aqq + t * apq;
                A[static_cast<size_t>(p) * C + q] = 0.0;
                A[static_cast<size_t>(q) * C + p] = 0.0;

                for (int32_t r = 0; r < C; ++r) {
                    if (r == p || r == q) continue;
                    double arp = A[static_cast<size_t>(r) * C + p];
                    double arq = A[static_cast<size_t>(r) * C + q];
                    double nrp = c * arp - s * arq;
                    double nrq = s * arp + c * arq;
                    A[static_cast<size_t>(r) * C + p] = nrp;
                    A[static_cast<size_t>(p) * C + r] = nrp;
                    A[static_cast<size_t>(r) * C + q] = nrq;
                    A[static_cast<size_t>(q) * C + r] = nrq;
                }
                for (int32_t r = 0; r < C; ++r) {
                    double vrp = evecs[static_cast<size_t>(r) * C + p];
                    double vrq = evecs[static_cast<size_t>(r) * C + q];
                    evecs[static_cast<size_t>(r) * C + p] = c * vrp - s * vrq;
                    evecs[static_cast<size_t>(r) * C + q] = s * vrp + c * vrq;
                }
            }
        }
    }
    evals.resize(static_cast<size_t>(C));
    for (int32_t i = 0; i < C; ++i) evals[i] = A[static_cast<size_t>(i) * C + i];
}

class StarterSolver final : public fmm_q::Solver {
public:
    StarterSolver(const fmm_q::MediumView& m, float tol, int32_t num_threads)
        : N_(m.N), Dp_(m.Dp), C_(m.C),
          beta_(m.beta), sigma_(m.sigma), tau_(m.tau), gamma_max_(m.gamma_max),
          tol_(tol), num_threads_(std::max(1, num_threads)) {
        const size_t n_dp = static_cast<size_t>(N_) * Dp_;
        const size_t n_c  = static_cast<size_t>(N_) * C_;
        const size_t c_c  = static_cast<size_t>(C_) * C_;

        P_.assign(m.P, m.P + n_dp);
        Omega_.assign(m.Omega, m.Omega + n_dp);
        Phi_.assign(m.Phi, m.Phi + N_);
        Length_.assign(m.Length, m.Length + N_);
        Length2_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) Length2_[i] = Length_[i] * Length_[i];
        Gamma_.assign(m.Gamma, m.Gamma + N_);
        Ks_.assign(m.Ks, m.Ks + c_c);
        W_.assign(m.W, m.W + c_c);
        B_.assign(m.B, m.B + n_c);

        // 归一化形变轴 u
        u_.resize(Dp_);
        double un2 = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            double v = static_cast<double>(m.EnvelopeAxis[d]);
            u_[d] = v;
            un2 += v * v;
        }
        double inv_u = (un2 > 0.0) ? (1.0 / std::sqrt(un2)) : 0.0;
        for (int32_t d = 0; d < Dp_; ++d) u_[d] *= inv_u;

        // 对 Ks 做对称特征分解：Ks = Q diag(eig_Ks) Q^T
        std::vector<double> ks64(c_c);
        for (size_t i = 0; i < c_c; ++i) ks64[i] = static_cast<double>(Ks_[i]);
        sym_eigen_jacobi(C_, ks64, ks_evals_, ks_Q_);
    }

    void solve(const fmm_q::PatchView& patch, float stretch_base, float feedback_gain,
               const float* X_in, float* Z_out) override {
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads_);
#endif
        // 1. 累积应用本批局部节点补丁
        for (int32_t k = 0; k < patch.count; ++k) {
            const int32_t idx = patch.node[k];
            for (int32_t d = 0; d < Dp_; ++d) {
                P_[static_cast<size_t>(idx) * Dp_ + d] = patch.P[static_cast<size_t>(k) * Dp_ + d];
                Omega_[static_cast<size_t>(idx) * Dp_ + d] = patch.Omega[static_cast<size_t>(k) * Dp_ + d];
            }
            Phi_[idx] = patch.Phi[k];
            Length_[idx] = patch.Length[k];
            Length2_[idx] = Length_[idx] * Length_[idx];
        }

        const size_t nc = static_cast<size_t>(N_) * C_;
        std::vector<double> X(nc);
        std::vector<double> G_diag(N_);
        double x_sq = 0.0;
        for (int32_t i = 0; i < N_; ++i) {
            double rsq = 0.0;
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double v = static_cast<double>(X_in[base + c]);
                X[base + c] = v;
                rsq += v * v;
            }
            x_sq += rsq;
            double gi = 0.25 + 0.75 * (rsq / (static_cast<double>(C_) + rsq));
            G_diag[i] = static_cast<double>(Gamma_[i]) * gi;
        }
        const double S_X = std::max(1.0, std::sqrt(x_sq));

        const double lam0 = static_cast<double>(stretch_base);
        const double kappa = static_cast<double>(feedback_gain);
        std::vector<double> Z = X;

        if (kappa <= 0.0 || lam0 >= 1.0) {
            solve_fixed_lambda(lam0, X, G_diag, Z, tol_ * 0.15);
        } else {
            // 计算居中投影反馈方向 V_hat = normalize(diag(r_i) X Ks)
            std::vector<double> r(N_, 0.0);
            double r_mean = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                double proj = 0.0;
                const size_t pb = static_cast<size_t>(i) * Dp_;
                for (int32_t d = 0; d < Dp_; ++d) proj += u_[d] * static_cast<double>(P_[pb + d]);
                r[i] = proj;
                r_mean += proj;
            }
            r_mean /= static_cast<double>(N_);
            for (int32_t i = 0; i < N_; ++i) r[i] -= r_mean;

            std::vector<double> V_hat(nc, 0.0);
            double vsq = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double s = 0.0;
                    for (int32_t k = 0; k < C_; ++k) s += X[base + k] * static_cast<double>(Ks_[static_cast<size_t>(k) * C_ + c]);
                    double v = r[i] * s;
                    V_hat[base + c] = v;
                    vsq += v * v;
                }
            }
            if (vsq > 0.0) {
                double inv = 1.0 / std::sqrt(vsq);
                for (double& v : V_hat) v *= inv;
            }

            auto feedback_val = [&](const std::vector<double>& Zc) -> double {
                double dot = 0.0;
                for (size_t i = 0; i < nc; ++i) dot += V_hat[i] * (Zc[i] - X[i]);
                return std::min(1.0, lam0 + kappa * std::abs(dot) / S_X);
            };

            // 括区间 Illinois + 二分回退求根 h(lambda) = lambda - f(Z_lambda) = 0
            double lo = lam0, hi = 1.0;
            std::vector<double> Z_lo = X, Z_hi = X;
            solve_fixed_lambda(lo, X, G_diag, Z_lo, tol_ * 0.05);
            double h_lo = lo - feedback_val(Z_lo);
            if (std::abs(h_lo) <= 1e-6 * tol_) {
                Z = std::move(Z_lo);
            } else {
                Z_hi = Z_lo;
                solve_fixed_lambda(hi, X, G_diag, Z_hi, tol_ * 0.05);
                double h_hi = hi - feedback_val(Z_hi);
                if (std::abs(h_hi) <= 1e-6 * tol_) {
                    Z = std::move(Z_hi);
                } else {
                    Z = Z_lo;
                    int prev_side = 0;
                    int slow = 0;
                    for (int it = 0; it < 20; ++it) {
                        double w = hi - lo;
                        double mid = (h_hi != h_lo) ? (lo - h_lo * w / (h_hi - h_lo)) : (0.5 * (lo + hi));
                        if (slow >= 3 || !(lo < mid && mid < hi)) {
                            mid = lo + 0.5 * w;
                            slow = 0;
                        }
                        solve_fixed_lambda(mid, X, G_diag, Z, tol_ * 0.05);
                        double hm = mid - feedback_val(Z);
                        if (std::abs(hm) <= 1e-4 * tol_ || w <= 1e-6) break;
                        if (hm < 0.0) {
                            lo = mid; h_lo = hm;
                            if (prev_side == -1) h_hi *= 0.5;
                            prev_side = -1;
                        } else {
                            hi = mid; h_hi = hm;
                            if (prev_side == 1) h_lo *= 0.5;
                            prev_side = 1;
                        }
                        slow = ((hi - lo) > 0.75 * w) ? (slow + 1) : 0;
                    }
                }
            }
        }

        for (size_t i = 0; i < nc; ++i) Z_out[i] = static_cast<float>(Z[i]);
    }

private:
    void compute_inv_sqrt_s(double lambda, std::vector<double>& inv_sqrt_s) const {
        inv_sqrt_s.resize(N_);
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N_; ++i) {
            const float* pi = P_.data() + static_cast<size_t>(i) * Dp_;
            const double l2i = static_cast<double>(Length2_[i]);
            double dsum = 0.0;
            for (int32_t j = 0; j < N_; ++j) {
                if (j == i) continue;
                const float* pj = P_.data() + static_cast<size_t>(j) * Dp_;
                double dist2 = 0.0, udot = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double diff = static_cast<double>(pj[d]) - static_cast<double>(pi[d]);
                    dist2 += diff * diff;
                    udot += u_[d] * diff;
                }
                double inv_sc = 1.0 / (l2i + static_cast<double>(Length2_[j]));
                dsum += std::exp(-(dist2 + lambda * udot * udot) * inv_sc);
            }
            inv_sqrt_s[i] = 1.0 / std::sqrt(static_cast<double>(beta_) + dsum);
        }
    }

    // 标量矩阵无显式存储核乘：mode 1 = C*V, mode 2 = S*V, mode 3 = 同时算 C*V 和 S*V
    void matvec_kernel(double lambda, const std::vector<double>& isq,
                       const std::vector<double>& V,
                       std::vector<double>* CV, std::vector<double>* SV) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        if (CV) CV->assign(nc, 0.0);
        if (SV) SV->assign(nc, 0.0);

        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N_; ++i) {
            const float* pi = P_.data() + static_cast<size_t>(i) * Dp_;
            const float* omi = Omega_.data() + static_cast<size_t>(i) * Dp_;
            const double phi_i = static_cast<double>(Phi_[i]);
            const double l2i = static_cast<double>(Length2_[i]);
            const double isq_i = isq[i];
            double* cv_i = CV ? (CV->data() + static_cast<size_t>(i) * C_) : nullptr;
            double* sv_i = SV ? (SV->data() + static_cast<size_t>(i) * C_) : nullptr;

            for (int32_t j = 0; j < N_; ++j) {
                if (j == i) continue;
                const float* pj = P_.data() + static_cast<size_t>(j) * Dp_;
                const float* omj = Omega_.data() + static_cast<size_t>(j) * Dp_;
                double dist2 = 0.0, udot = 0.0, wc = 0.0, ws = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double diff = static_cast<double>(pj[d]) - static_cast<double>(pi[d]);
                    dist2 += diff * diff;
                    udot += u_[d] * diff;
                    if (cv_i) wc += static_cast<double>(omi[d]) * diff;
                    if (sv_i) ws += (static_cast<double>(omi[d]) + static_cast<double>(omj[d])) * diff;
                }
                double inv_sc = 1.0 / (l2i + static_cast<double>(Length2_[j]));
                double amp = std::exp(-(dist2 + lambda * udot * udot) * inv_sc) * isq_i * isq[j];
                double dphi = phi_i - static_cast<double>(Phi_[j]);
                const double* vj = V.data() + static_cast<size_t>(j) * C_;
                if (cv_i) {
                    double c_ij = amp * std::cos(wc + dphi);
                    for (int32_t c = 0; c < C_; ++c) cv_i[c] += c_ij * vj[c];
                }
                if (sv_i) {
                    double s_ij = amp * std::sin(0.5 * ws + dphi);
                    for (int32_t c = 0; c < C_; ++c) sv_i[c] += s_ij * vj[c];
                }
            }
        }
    }

    // 求解 (I + sigma S * Ks) Z = RHS：先转入 Ks 特征基，各通道并行 CGNR 求解 (I - alpha_c^2 S^2) y = (I - alpha_c S) rhs
    void solve_dispersive_cgnr(double lambda, const std::vector<double>& isq,
                               const std::vector<double>& rhs,
                               std::vector<double>& Z,
                               double rel_tol) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        if (sigma_ == 0.0f) {
            Z = rhs;
            return;
        }
        // 转到 Ks 特征基：B_eig = rhs * Q, Y = Z * Q
        std::vector<double> B_eig(nc, 0.0), Y(nc, 0.0);
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double sb = 0.0, sy = 0.0;
                for (int32_t k = 0; k < C_; ++k) {
                    double qkc = ks_Q_[static_cast<size_t>(k) * C_ + c];
                    sb += rhs[base + k] * qkc;
                    sy += Z[base + k] * qkc;
                }
                B_eig[base + c] = sb;
                Y[base + c] = sy;
            }
        }

        // 计算法方程右端 R0 = (I - alpha S)(B_eig - (I + alpha S) Y) = B_eig - Y - alpha S(B_eig + Y) + alpha^2 S^2 Y
        // 更简单直接：残差 r_orig = B_eig - Y - alpha S Y；法方程残差 g = (I - alpha S) r_orig
        std::vector<double> SY, Sr, Sp, S2p;
        matvec_kernel(lambda, isq, Y, nullptr, &SY);

        std::vector<double> r_orig(nc);
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                r_orig[base + c] = B_eig[base + c] - Y[base + c] - alpha * SY[base + c];
            }
        }
        matvec_kernel(lambda, isq, r_orig, nullptr, &Sr);

        std::vector<double> R_cg(nc), P_cg(nc);
        std::vector<double> rr(C_, 0.0), b_norm2(C_, 0.0);
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                double g = r_orig[base + c] - alpha * Sr[base + c];
                R_cg[base + c] = g;
                P_cg[base + c] = g;
                rr[c] += g * g;
                b_norm2[c] += B_eig[base + c] * B_eig[base + c];
            }
        }

        for (int it = 0; it < 60; ++it) {
            bool all_done = true;
            for (int32_t c = 0; c < C_; ++c) {
                if (rr[c] > rel_tol * rel_tol * std::max(1e-24, b_norm2[c])) {
                    all_done = false;
                    break;
                }
            }
            if (all_done) break;

            // M_c p = (I - alpha_c^2 S^2) p，由于 S^T = -S，(p, M_c p) = ||p||^2 + alpha_c^2 ||S p||^2
            matvec_kernel(lambda, isq, P_cg, nullptr, &Sp);
            matvec_kernel(lambda, isq, Sp, nullptr, &S2p);

            std::vector<double> pAp(C_, 0.0);
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                    double ap = P_cg[base + c] - (alpha * alpha) * S2p[base + c];
                    pAp[c] += P_cg[base + c] * ap;
                }
            }

            std::vector<double> step(C_, 0.0), rr_new(C_, 0.0);
            for (int32_t c = 0; c < C_; ++c) {
                step[c] = (pAp[c] > 1e-30) ? (rr[c] / pAp[c]) : 0.0;
            }
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                    double ap = P_cg[base + c] - (alpha * alpha) * S2p[base + c];
                    Y[base + c] += step[c] * P_cg[base + c];
                    R_cg[base + c] -= step[c] * ap;
                    rr_new[c] += R_cg[base + c] * R_cg[base + c];
                }
            }
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double beta_cg = (rr[c] > 1e-30) ? (rr_new[c] / rr[c]) : 0.0;
                    P_cg[base + c] = R_cg[base + c] + beta_cg * P_cg[base + c];
                }
            }
            rr.swap(rr_new);
        }

        // 转回原通道基 Z = Y * Q^T
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double s = 0.0;
                for (int32_t k = 0; k < C_; ++k) s += Y[base + k] * ks_Q_[static_cast<size_t>(c) * C_ + k];
                Z[base + c] = s;
            }
        }
    }

    // 外层严格压缩 IMEX 不动点迭代 Z_{k+1} = L^{-1}(Phi_X(Z_k))
    void solve_fixed_lambda(double lambda, const std::vector<double>& X,
                            const std::vector<double>& G_diag,
                            std::vector<double>& Z, double target_rel) const {
        std::vector<double> isq;
        compute_inv_sqrt_s(lambda, isq);

        const size_t nc = static_cast<size_t>(N_) * C_;
        const double tau_d = static_cast<double>(tau_);
        const double inv_tau = 1.0 / tau_d;
        const double mu_lb = std::max(0.02, 1.0 - static_cast<double>(gamma_max_));

        std::vector<double> CZ, SZ, rhs(nc);
        for (int iter = 0; iter < 80; ++iter) {
            matvec_kernel(lambda, isq, Z, &CZ, &SZ);

            double res_sq = 0.0, resp_sq = 0.0;
            #pragma omp parallel for schedule(static) reduction(+:res_sq,resp_sq)
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                const double gi = G_diag[i];
                for (int32_t c = 0; c < C_; ++c) {
                    double cz_wt = 0.0;
                    const float* wc = W_.data() + static_cast<size_t>(c) * C_;
                    for (int32_t k = 0; k < C_; ++k) cz_wt += CZ[base + k] * static_cast<double>(wc[k]);
                    double sz_ks = 0.0;
                    for (int32_t k = 0; k < C_; ++k) sz_ks += SZ[base + k] * static_cast<double>(Ks_[static_cast<size_t>(k) * C_ + c]);
                    double src = X[base + c] + gi * tau_d * std::tanh((cz_wt + static_cast<double>(B_[base + c])) * inv_tau);
                    rhs[base + c] = src;
                    double rv = Z[base + c] + static_cast<double>(sigma_) * sz_ks - src;
                    res_sq += rv * rv;
                    double dz = Z[base + c] - X[base + c];
                    resp_sq += dz * dz;
                }
            }
            double res = std::sqrt(res_sq);
            double resp = std::sqrt(resp_sq);
            if (iter > 0 && res / mu_lb <= target_rel * std::max(1e-12, resp)) {
                break;
            }
            double inner_tol = std::clamp(0.1 * res / std::max(1.0, resp), 1e-8, 1e-2);
            solve_dispersive_cgnr(lambda, isq, rhs, Z, inner_tol);
        }
    }

    int32_t N_, Dp_, C_;
    float beta_, sigma_, tau_, gamma_max_, tol_;
    int32_t num_threads_;
    std::vector<float> P_, Omega_, Phi_, Length_, Length2_, Gamma_, Ks_, W_, B_;
    std::vector<double> u_, ks_evals_, ks_Q_;
};

} // namespace

namespace fmm_q {

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t /*expected_queries*/,
                                      int32_t num_threads) {
    return std::make_unique<StarterSolver>(medium, tol, num_threads);
}

} // namespace fmm_q
