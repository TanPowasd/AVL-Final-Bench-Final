// 《FMM?》公开多线程分块基线（agents/baselines/imex_cgnr_omp.cpp）
// 采用 SoA 分块 OpenMP 双核评估（FP32 计算包络/三角，FP64 行累加）、
// 外层短窗 Anderson 加速 IMEX + 内层 Ks 谱解耦 CGNR + 闭环保号括区间求根。

#include "fmm_q.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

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

// 求解小型 m x m 线性方程组（带轻微 Tikhonov 正则化，供短窗 Anderson 加速使用）
bool solve_small_linear(int m, std::vector<double>& A, std::vector<double>& b, std::vector<double>& x) {
    x.assign(m, 0.0);
    for (int i = 0; i < m; ++i) A[static_cast<size_t>(i) * m + i] += 1e-12;
    for (int col = 0; col < m; ++col) {
        int piv = col;
        double best = std::abs(A[static_cast<size_t>(col) * m + col]);
        for (int r = col + 1; r < m; ++r) {
            double v = std::abs(A[static_cast<size_t>(r) * m + col]);
            if (v > best) { best = v; piv = r; }
        }
        if (best <= 1e-18) return false;
        if (piv != col) {
            for (int j = col; j < m; ++j) std::swap(A[static_cast<size_t>(col) * m + j], A[static_cast<size_t>(piv) * m + j]);
            std::swap(b[col], b[piv]);
        }
        double inv_p = 1.0 / A[static_cast<size_t>(col) * m + col];
        for (int r = col + 1; r < m; ++r) {
            double f = A[static_cast<size_t>(r) * m + col] * inv_p;
            for (int j = col; j < m; ++j) A[static_cast<size_t>(r) * m + j] -= f * A[static_cast<size_t>(col) * m + j];
            b[r] -= f * b[col];
        }
    }
    for (int i = m - 1; i >= 0; --i) {
        double s = b[i];
        for (int j = i + 1; j < m; ++j) s -= A[static_cast<size_t>(i) * m + j] * x[j];
        x[i] = s / A[static_cast<size_t>(i) * m + i];
    }
    return true;
}

class ImexCgnrOmpSolver final : public fmm_q::Solver {
public:
    ImexCgnrOmpSolver(const fmm_q::MediumView& m, float tol, int32_t num_threads)
        : N_(m.N), Dp_(m.Dp), C_(m.C),
          beta_(m.beta), sigma_(m.sigma), tau_(m.tau), gamma_max_(m.gamma_max),
          tol_(tol), num_threads_(std::max(1, num_threads)) {
        P_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Omega_soa_.resize(static_cast<size_t>(Dp_) * N_);
        for (int32_t i = 0; i < N_; ++i) {
            for (int32_t d = 0; d < Dp_; ++d) {
                P_soa_[static_cast<size_t>(d) * N_ + i] = m.P[static_cast<size_t>(i) * Dp_ + d];
                Omega_soa_[static_cast<size_t>(d) * N_ + i] = m.Omega[static_cast<size_t>(i) * Dp_ + d];
            }
        }
        Phi_.assign(m.Phi, m.Phi + N_);
        Length_.assign(m.Length, m.Length + N_);
        Length2_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) Length2_[i] = Length_[i] * Length_[i];
        Gamma_.assign(m.Gamma, m.Gamma + N_);
        Ks_.assign(m.Ks, m.Ks + static_cast<size_t>(C_) * C_);
        W_.assign(m.W, m.W + static_cast<size_t>(C_) * C_);
        B_.assign(m.B, m.B + static_cast<size_t>(N_) * C_);

        u_.resize(Dp_);
        u_f32_.resize(Dp_);
        double un2 = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            double v = static_cast<double>(m.EnvelopeAxis[d]);
            u_[d] = v;
            un2 += v * v;
        }
        double inv_u = (un2 > 0.0) ? (1.0 / std::sqrt(un2)) : 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            u_[d] *= inv_u;
            u_f32_[d] = static_cast<float>(u_[d]);
        }

        std::vector<double> ks64(static_cast<size_t>(C_) * C_);
        for (size_t i = 0; i < ks64.size(); ++i) ks64[i] = static_cast<double>(Ks_[i]);
        sym_eigen_jacobi(C_, ks64, ks_evals_, ks_Q_);

        // 预计算初始 lambda=0 下的度数，便于静态场景跨查询复用
        cached_lambda_ = 0.0;
        has_cached_deg_ = false;
    }

    void solve(const fmm_q::PatchView& patch, float stretch_base, float feedback_gain,
               const float* X_in, float* Z_out) override {
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads_);
#endif
        if (patch.count > 0) {
            for (int32_t k = 0; k < patch.count; ++k) {
                const int32_t idx = patch.node[k];
                for (int32_t d = 0; d < Dp_; ++d) {
                    P_soa_[static_cast<size_t>(d) * N_ + idx] = patch.P[static_cast<size_t>(k) * Dp_ + d];
                    Omega_soa_[static_cast<size_t>(d) * N_ + idx] = patch.Omega[static_cast<size_t>(k) * Dp_ + d];
                }
                Phi_[idx] = patch.Phi[k];
                Length_[idx] = patch.Length[k];
                Length2_[idx] = Length_[idx] * Length_[idx];
            }
            has_cached_deg_ = false;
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
            G_diag[i] = static_cast<double>(Gamma_[i]) * (0.25 + 0.75 * rsq / (static_cast<double>(C_) + rsq));
        }
        const double S_X = std::max(1.0, std::sqrt(x_sq));

        const double lam0 = static_cast<double>(stretch_base);
        const double kappa = static_cast<double>(feedback_gain);
        std::vector<double> Z = X;

        if (kappa <= 0.0 || lam0 >= 1.0) {
            solve_fixed_lambda(lam0, X, G_diag, Z, tol_ * 0.15);
        } else {
            std::vector<double> r(N_, 0.0);
            double r_mean = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                double proj = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) proj += u_[d] * static_cast<double>(P_soa_[static_cast<size_t>(d) * N_ + i]);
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

            double lo = lam0, hi = 1.0;
            std::vector<double> Z_lo = X, Z_hi = X;
            solve_fixed_lambda(lo, X, G_diag, Z_lo, tol_ * 0.04);
            double h_lo = lo - feedback_val(Z_lo);
            if (std::abs(h_lo) <= 1e-5 * tol_) {
                Z = std::move(Z_lo);
            } else {
                Z_hi = Z_lo;
                solve_fixed_lambda(hi, X, G_diag, Z_hi, tol_ * 0.04);
                double h_hi = hi - feedback_val(Z_hi);
                if (std::abs(h_hi) <= 1e-5 * tol_) {
                    Z = std::move(Z_hi);
                } else {
                    Z = Z_lo;
                    int prev_side = 0;
                    int slow = 0;
                    for (int it = 0; it < 20; ++it) {
                        double w = hi - lo;
                        double mid = (h_hi != h_lo) ? (lo - h_lo * w / (h_hi - h_lo)) : (lo + 0.5 * w);
                        if (slow >= 3 || !(lo < mid && mid < hi)) {
                            mid = lo + 0.5 * w;
                            slow = 0;
                        }
                        solve_fixed_lambda(mid, X, G_diag, Z, tol_ * 0.04);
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
    void get_degrees(double lambda, std::vector<float>& isq_out, double& eta_out) {
        if (has_cached_deg_ && cached_lambda_ == lambda) {
            isq_out = cached_isq_;
            eta_out = cached_eta_;
            return;
        }
        isq_out.resize(N_);
        const int32_t n = N_;
        const int32_t dp = Dp_;
        const float lam_f = static_cast<float>(lambda);
        const float* P = P_soa_.data();
        const float* L2 = Length2_.data();
        const float* uv = u_f32_.data();

        double eta = 0.0;
        #pragma omp parallel for schedule(static) reduction(max:eta)
        for (int32_t i = 0; i < n; ++i) {
            float pi[32];
            for (int32_t d = 0; d < dp; ++d) pi[d] = P[static_cast<size_t>(d) * n + i];
            const float l2i = L2[i];
            double dsum = 0.0;
            for (int32_t j = 0; j < n; ++j) {
                if (j == i) continue;
                float dist2 = 0.0f, udot = 0.0f;
                for (int32_t d = 0; d < dp; ++d) {
                    float diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                    dist2 += diff * diff;
                    udot += uv[d] * diff;
                }
                float inv_sc = 1.0f / (l2i + L2[j]);
                dsum += static_cast<double>(std::exp(-(dist2 + lam_f * udot * udot) * inv_sc));
            }
            double si = static_cast<double>(beta_) + dsum;
            isq_out[i] = static_cast<float>(1.0 / std::sqrt(si));
            double r = dsum / si;
            if (r > eta) eta = r;
        }
        cached_lambda_ = lambda;
        cached_isq_ = isq_out;
        cached_eta_ = eta;
        has_cached_deg_ = true;
        eta_out = eta;
    }

    // 分块 FP32 核评估 + FP64 行累加
    void matvec_tiled(double lambda, const std::vector<float>& isq,
                      const double* V, double* CV, double* SV) const {
        static constexpr int32_t BI = 32;
        static constexpr int32_t BJ = 64;
        const int32_t n = N_;
        const int32_t dp = Dp_;
        const int32_t c_dim = C_;
        const float lam_f = static_cast<float>(lambda);
        const float* P = P_soa_.data();
        const float* Om = Omega_soa_.data();
        const float* Ph = Phi_.data();
        const float* L2 = Length2_.data();
        const float* uv = u_f32_.data();
        const float* isqp = isq.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i0 = 0; i0 < n; i0 += BI) {
            const int32_t i1 = std::min(i0 + BI, n);
            const int32_t bi_len = i1 - i0;
            std::vector<double> acc_c(CV ? static_cast<size_t>(bi_len) * c_dim : 0, 0.0);
            std::vector<double> acc_s(SV ? static_cast<size_t>(bi_len) * c_dim : 0, 0.0);

            float pi_b[BI][32], omi_b[BI][32], phi_b[BI], l2i_b[BI], isqi_b[BI];
            for (int32_t bi = 0; bi < bi_len; ++bi) {
                int32_t i = i0 + bi;
                for (int32_t d = 0; d < dp; ++d) {
                    pi_b[bi][d] = P[static_cast<size_t>(d) * n + i];
                    omi_b[bi][d] = Om[static_cast<size_t>(d) * n + i];
                }
                phi_b[bi] = Ph[i];
                l2i_b[bi] = L2[i];
                isqi_b[bi] = isqp[i];
            }
            float pj_b[BJ][32], omj_b[BJ][32], phj_b[BJ], l2j_b[BJ], isqj_b[BJ];
            float c_row[BJ], s_row[BJ];

            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                const int32_t j1 = std::min(j0 + BJ, n);
                const int32_t bj_len = j1 - j0;
                for (int32_t bj = 0; bj < bj_len; ++bj) {
                    int32_t j = j0 + bj;
                    for (int32_t d = 0; d < dp; ++d) {
                        pj_b[bj][d] = P[static_cast<size_t>(d) * n + j];
                        omj_b[bj][d] = Om[static_cast<size_t>(d) * n + j];
                    }
                    phj_b[bj] = Ph[j];
                    l2j_b[bj] = L2[j];
                    isqj_b[bj] = isqp[j];
                }
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    const int32_t i = i0 + bi;
                    const float* pi = pi_b[bi];
                    const float* omi = omi_b[bi];
                    const float ph_i = phi_b[bi];
                    const float l2_i = l2i_b[bi];
                    const float isq_i = isqi_b[bi];

                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        const int32_t j = j0 + bj;
                        if (i == j) { c_row[bj] = 0.0f; s_row[bj] = 0.0f; continue; }
                        float dist2 = 0.0f, udot = 0.0f, wc = 0.0f, ws = 0.0f;
                        for (int32_t d = 0; d < dp; ++d) {
                            float diff = pj_b[bj][d] - pi[d];
                            dist2 += diff * diff;
                            udot += uv[d] * diff;
                            if (CV) wc += omi[d] * diff;
                            if (SV) ws += (omi[d] + omj_b[bj][d]) * diff;
                        }
                        float inv_sc = 1.0f / (l2_i + l2j_b[bj]);
                        float amp = std::exp(-(dist2 + lam_f * udot * udot) * inv_sc) * isq_i * isqj_b[bj];
                        float dphi = ph_i - phj_b[bj];
                        if (CV) c_row[bj] = amp * std::cos(wc + dphi);
                        if (SV) s_row[bj] = amp * std::sin(0.5f * ws + dphi);
                    }

                    if (CV && SV) {
                        double* ac = acc_c.data() + static_cast<size_t>(bi) * c_dim;
                        double* as = acc_s.data() + static_cast<size_t>(bi) * c_dim;
                        for (int32_t bj = 0; bj < bj_len; ++bj) {
                            double cv = static_cast<double>(c_row[bj]);
                            double sv = static_cast<double>(s_row[bj]);
                            const double* vj = V + static_cast<size_t>(j0 + bj) * c_dim;
                            for (int32_t c = 0; c < c_dim; ++c) {
                                ac[c] += cv * vj[c];
                                as[c] += sv * vj[c];
                            }
                        }
                    } else if (SV) {
                        double* as = acc_s.data() + static_cast<size_t>(bi) * c_dim;
                        for (int32_t bj = 0; bj < bj_len; ++bj) {
                            double sv = static_cast<double>(s_row[bj]);
                            const double* vj = V + static_cast<size_t>(j0 + bj) * c_dim;
                            for (int32_t c = 0; c < c_dim; ++c) as[c] += sv * vj[c];
                        }
                    } else if (CV) {
                        double* ac = acc_c.data() + static_cast<size_t>(bi) * c_dim;
                        for (int32_t bj = 0; bj < bj_len; ++bj) {
                            double cv = static_cast<double>(c_row[bj]);
                            const double* vj = V + static_cast<size_t>(j0 + bj) * c_dim;
                            for (int32_t c = 0; c < c_dim; ++c) ac[c] += cv * vj[c];
                        }
                    }
                }
            }
            if (CV) std::memcpy(CV + static_cast<size_t>(i0) * c_dim, acc_c.data(), acc_c.size() * sizeof(double));
            if (SV) std::memcpy(SV + static_cast<size_t>(i0) * c_dim, acc_s.data(), acc_s.size() * sizeof(double));
        }
    }

    // Ks 特征基解耦 CGNR 求解 L(Z) = rhs
    void solve_dispersive_cgnr(double lambda, const std::vector<float>& isq,
                               const std::vector<double>& rhs,
                               std::vector<double>& Z, double rel_tol) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        if (sigma_ == 0.0f) { Z = rhs; return; }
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
        std::vector<double> SY(nc), Sr(nc), Sp(nc), S2p(nc), r_orig(nc), R_cg(nc), P_cg(nc);
        matvec_tiled(lambda, isq, Y.data(), nullptr, SY.data());
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                r_orig[base + c] = B_eig[base + c] - Y[base + c] - alpha * SY[base + c];
            }
        }
        matvec_tiled(lambda, isq, r_orig.data(), nullptr, Sr.data());
        std::vector<double> rr(C_, 0.0), bn2(C_, 0.0);
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double alpha = static_cast<double>(sigma_) * ks_evals_[c];
                double g = r_orig[base + c] - alpha * Sr[base + c];
                R_cg[base + c] = g;
                P_cg[base + c] = g;
                rr[c] += g * g;
                bn2[c] += B_eig[base + c] * B_eig[base + c];
            }
        }
        for (int it = 0; it < 50; ++it) {
            bool done = true;
            for (int32_t c = 0; c < C_; ++c) {
                if (rr[c] > rel_tol * rel_tol * std::max(1e-24, bn2[c])) { done = false; break; }
            }
            if (done) break;
            matvec_tiled(lambda, isq, P_cg.data(), nullptr, Sp.data());
            matvec_tiled(lambda, isq, Sp.data(), nullptr, S2p.data());
            std::vector<double> pAp(C_, 0.0);
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double a2 = static_cast<double>(sigma_) * ks_evals_[c];
                    a2 *= a2;
                    pAp[c] += P_cg[base + c] * (P_cg[base + c] - a2 * S2p[base + c]);
                }
            }
            std::vector<double> step(C_, 0.0), rr_new(C_, 0.0);
            for (int32_t c = 0; c < C_; ++c) step[c] = (pAp[c] > 1e-30) ? (rr[c] / pAp[c]) : 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double a2 = static_cast<double>(sigma_) * ks_evals_[c];
                    a2 *= a2;
                    double ap = P_cg[base + c] - a2 * S2p[base + c];
                    Y[base + c] += step[c] * P_cg[base + c];
                    R_cg[base + c] -= step[c] * ap;
                    rr_new[c] += R_cg[base + c] * R_cg[base + c];
                }
            }
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double b_cg = (rr[c] > 1e-30) ? (rr_new[c] / rr[c]) : 0.0;
                    P_cg[base + c] = R_cg[base + c] + b_cg * P_cg[base + c];
                }
            }
            rr.swap(rr_new);
        }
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

    // 短窗 Anderson(4) 加速外层 IMEX 不动点迭代 Z = L^{-1}(Phi_X(Z))
    void solve_fixed_lambda(double lambda, const std::vector<double>& X,
                            const std::vector<double>& G_diag,
                            std::vector<double>& Z, double target_rel) {
        std::vector<float> isq;
        double eta = 0.0;
        get_degrees(lambda, isq, eta);

        const size_t nc = static_cast<size_t>(N_) * C_;
        const double tau_d = static_cast<double>(tau_);
        const double inv_tau = 1.0 / tau_d;
        const double mu_lb = std::max(0.02, 1.0 - static_cast<double>(gamma_max_) * eta);

        std::vector<double> CZ(nc), SZ(nc), rhs(nc), G_next(nc);
        static constexpr int kWin = 4;
        std::vector<std::vector<double>> hist_g;
        std::vector<std::vector<double>> hist_f;

        for (int iter = 0; iter < 50; ++iter) {
            matvec_tiled(lambda, isq, Z.data(), CZ.data(), SZ.data());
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
            if (iter > 0 && res / mu_lb <= target_rel * std::max(1e-12, resp)) break;

            G_next = Z;
            double inner_tol = std::clamp(0.08 * res / std::max(1.0, resp), 1e-8, 5e-3);
            solve_dispersive_cgnr(lambda, isq, rhs, G_next, inner_tol);

            std::vector<double> f_cur(nc);
            for (size_t i = 0; i < nc; ++i) f_cur[i] = G_next[i] - Z[i];

            hist_g.push_back(G_next);
            hist_f.push_back(std::move(f_cur));
            if (static_cast<int>(hist_g.size()) > kWin + 1) {
                hist_g.erase(hist_g.begin());
                hist_f.erase(hist_f.begin());
            }

            const int m = static_cast<int>(hist_f.size()) - 1;
            if (m <= 0) {
                Z = hist_g.back();
            } else {
                // min || f_last - sum_k gamma_k (f_last - f_k) ||_2
                std::vector<double> gram(static_cast<size_t>(m) * m, 0.0);
                std::vector<double> rhs_a(m, 0.0);
                const auto& fl = hist_f.back();
                for (int a = 0; a < m; ++a) {
                    const auto& fa = hist_f[a];
                    double r_v = 0.0;
                    for (size_t i = 0; i < nc; ++i) r_v += (fl[i] - fa[i]) * fl[i];
                    rhs_a[a] = r_v;
                    for (int b = a; b < m; ++b) {
                        const auto& fb = hist_f[b];
                        double g_v = 0.0;
                        for (size_t i = 0; i < nc; ++i) g_v += (fl[i] - fa[i]) * (fl[i] - fb[i]);
                        gram[static_cast<size_t>(a) * m + b] = g_v;
                        gram[static_cast<size_t>(b) * m + a] = g_v;
                    }
                }
                std::vector<double> gamma_a;
                if (solve_small_linear(m, gram, rhs_a, gamma_a)) {
                    double w_last = 1.0;
                    for (int a = 0; a < m; ++a) w_last -= gamma_a[a];
                    std::fill(Z.begin(), Z.end(), 0.0);
                    for (size_t i = 0; i < nc; ++i) Z[i] = w_last * hist_g.back()[i];
                    for (int a = 0; a < m; ++a) {
                        double wa = gamma_a[a];
                        const auto& ga = hist_g[a];
                        for (size_t i = 0; i < nc; ++i) Z[i] += wa * ga[i];
                    }
                } else {
                    Z = hist_g.back();
                }
            }
        }
    }

    int32_t N_, Dp_, C_;
    float beta_, sigma_, tau_, gamma_max_, tol_;
    int32_t num_threads_;
    std::vector<float> P_soa_, Omega_soa_, Phi_, Length_, Length2_, Gamma_, Ks_, W_, B_, u_f32_;
    std::vector<double> u_, ks_evals_, ks_Q_;
    bool has_cached_deg_ = false;
    double cached_lambda_ = 0.0;
    double cached_eta_ = 0.0;
    std::vector<float> cached_isq_;
};

} // namespace

namespace fmm_q {

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t /*expected_queries*/,
                                      int32_t num_threads) {
    return std::make_unique<ImexCgnrOmpSolver>(medium, tol, num_threads);
}

} // namespace fmm_q
