// 《FMM?》私有精确算子同机计时锚点（agents/reference/ref_exact.cpp）
// 严格遵循 DESIGN.md §6.2 & §7.3：
// - 不使用几何压缩，主路径采用 SIMD 向量化 FP32 分块核评估 + FP64 行累加
// - 定形变求解采用 Inexact Newton-GMRES(m)（与 Ks 谱分析共同处理刚性色散）
// - 最终停机与闭环保号经独立精确 FP64 核扫描复核，严格认证：
//     B_Z <= 0.25 * tol * (||Z - X||_F - B_Z)
// - 若高相消场景下 FP32 核精度不足以通过认证，自动提升为精确 FP64 残差抛光，耗时一并计入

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

// 可自动 SIMD 向量化（AVX2/AVX-512）的高精度 FP32 指数近似（相对误差 < 3e-7，范围 x <= 0）
inline float simd_exp_neg_f32(float x) {
    if (x < -87.0f) return 0.0f;
    constexpr float kLog2e = 1.4426950408889634f;
    constexpr float kLn2Hi = 0.693359375f;
    constexpr float kLn2Lo = -2.12194440e-4f;
    float fx = std::floor(x * kLog2e + 0.5f);
    float r = (x - fx * kLn2Hi) - fx * kLn2Lo;
    // 5 阶 minimax 近似 exp(r) on [-ln2/2, ln2/2]
    float y = 1.9875691500e-4f;
    y = y * r + 1.3981999507e-3f;
    y = y * r + 8.3334519073e-3f;
    y = y * r + 4.1665795894e-2f;
    y = y * r + 1.6666665459e-1f;
    y = y * r + 5.0000001201e-1f;
    y = y * r * r + r + 1.0f;
    int32_t k = static_cast<int32_t>(fx);
    uint32_t pow2_bits = static_cast<uint32_t>(k + 127) << 23;
    float pow2;
    std::memcpy(&pow2, &pow2_bits, sizeof(float));
    return y * pow2;
}

// 可自动 SIMD 向量化的高精度 FP32 sin/cos 近似（Cody-Waite 范围归约 + 7 阶多项式）
inline void simd_sincos_f32(float x, float& s_out, float& c_out) {
    constexpr float kInvTwoPi = 0.15915494309189535f;
    constexpr float kTwoPiHi  = 6.28125f;
    constexpr float kTwoPiMid = 1.9353071795864769e-3f;
    constexpr float kTwoPiLo  = 2.6606498924212979e-7f;
    constexpr float kInvPiOver2 = 0.6366197723675814f;
    constexpr float kPiOver2Hi = 1.5703125f;
    constexpr float kPiOver2Lo = 4.83826794897e-4f;

    // 先归约至 [-pi, pi]
    float n2pi = std::floor(x * kInvTwoPi + 0.5f);
    float xr = ((x - n2pi * kTwoPiHi) - n2pi * kTwoPiMid) - n2pi * kTwoPiLo;

    // 归约至 [-pi/4, pi/4]
    float qf = std::floor(xr * kInvPiOver2 + 0.5f);
    int32_t q = static_cast<int32_t>(qf);
    float r = (xr - qf * kPiOver2Hi) - qf * kPiOver2Lo;
    float r2 = r * r;

    // sin(r) ~ r + r^3 * (-1/6 + r^2*(1/120 + r^2*(-1/5040)))
    float s = ((-1.9515295891e-4f * r2 + 8.3321608736e-3f) * r2 - 1.6666654611e-1f) * r2 * r + r;
    // cos(r) ~ 1 - r^2/2 + r^4*(1/24 + r^2*(-1/720 + r^2*(1/40320)))
    float c = ((2.443315711809948e-5f * r2 - 1.388731625493765e-3f) * r2 + 4.166664568298827e-2f) * r2 * r2 - 0.5f * r2 + 1.0f;

    int32_t quad = q & 3;
    float sv = (quad & 1) ? c : s;
    float cv = (quad & 1) ? -s : c;
    if (quad & 2) { sv = -sv; cv = -cv; }
    s_out = sv;
    c_out = cv;
}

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

double spectral_norm_general(int32_t C, const std::vector<double>& M) {
    std::vector<double> MtM(static_cast<size_t>(C) * C, 0.0);
    for (int32_t i = 0; i < C; ++i)
        for (int32_t j = 0; j < C; ++j)
            for (int32_t k = 0; k < C; ++k)
                MtM[static_cast<size_t>(i) * C + j] += M[static_cast<size_t>(k) * C + i] * M[static_cast<size_t>(k) * C + j];
    std::vector<double> ev, ec;
    sym_eigen_jacobi(C, MtM, ev, ec);
    double mx = 0.0;
    for (double v : ev) mx = std::max(mx, v);
    return std::sqrt(mx);
}

class RefExactSolver final : public fmm_q::Solver {
public:
    RefExactSolver(const fmm_q::MediumView& m, float tol, int32_t num_threads)
        : N_(m.N), Dp_(m.Dp), C_(m.C),
          beta_(m.beta), sigma_(m.sigma), tau_(m.tau), gamma_max_(m.gamma_max),
          tol_(tol), num_threads_(std::max(1, num_threads)) {
        P_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Om_soa_.resize(static_cast<size_t>(Dp_) * N_);
        P64_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Om64_soa_.resize(static_cast<size_t>(Dp_) * N_);
        for (int32_t i = 0; i < N_; ++i) {
            for (int32_t d = 0; d < Dp_; ++d) {
                float pv = m.P[static_cast<size_t>(i) * Dp_ + d];
                float ov = m.Omega[static_cast<size_t>(i) * Dp_ + d];
                P_soa_[static_cast<size_t>(d) * N_ + i] = pv;
                Om_soa_[static_cast<size_t>(d) * N_ + i] = ov;
                P64_soa_[static_cast<size_t>(d) * N_ + i] = static_cast<double>(pv);
                Om64_soa_[static_cast<size_t>(d) * N_ + i] = static_cast<double>(ov);
            }
        }
        Phi_.assign(m.Phi, m.Phi + N_);
        Length_.assign(m.Length, m.Length + N_);
        Length2_.resize(N_);
        Length2_64_.resize(N_);
        Phi64_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) {
            Phi64_[i] = static_cast<double>(Phi_[i]);
            double lv = static_cast<double>(Length_[i]);
            Length2_64_[i] = lv * lv;
            Length2_[i] = static_cast<float>(Length2_64_[i]);
        }
        Gamma_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) Gamma_[i] = static_cast<double>(m.Gamma[i]);

        const size_t cc = static_cast<size_t>(C_) * C_;
        Ks_.resize(cc);
        W_.resize(cc);
        for (size_t i = 0; i < cc; ++i) {
            Ks_[i] = static_cast<double>(m.Ks[i]);
            W_[i] = static_cast<double>(m.W[i]);
        }
        std::vector<double> ev, ec;
        sym_eigen_jacobi(C_, Ks_, ev, ec);
        norm_Ks_ = 0.0;
        for (double v : ev) norm_Ks_ = std::max(norm_Ks_, std::abs(v));
        norm_W_ = spectral_norm_general(C_, W_);

        const size_t nc = static_cast<size_t>(N_) * C_;
        B_.resize(nc);
        for (size_t i = 0; i < nc; ++i) B_[i] = static_cast<double>(m.B[i]);

        u64_.resize(Dp_);
        u32_.resize(Dp_);
        double un2 = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            double v = static_cast<double>(m.EnvelopeAxis[d]);
            u64_[d] = v;
            un2 += v * v;
        }
        double inv_u = (un2 > 0.0) ? (1.0 / std::sqrt(un2)) : 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            u64_[d] *= inv_u;
            u32_[d] = static_cast<float>(u64_[d]);
        }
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
                    float pv = patch.P[static_cast<size_t>(k) * Dp_ + d];
                    float ov = patch.Omega[static_cast<size_t>(k) * Dp_ + d];
                    P_soa_[static_cast<size_t>(d) * N_ + idx] = pv;
                    Om_soa_[static_cast<size_t>(d) * N_ + idx] = ov;
                    P64_soa_[static_cast<size_t>(d) * N_ + idx] = static_cast<double>(pv);
                    Om64_soa_[static_cast<size_t>(d) * N_ + idx] = static_cast<double>(ov);
                }
                Phi_[idx] = patch.Phi[k];
                Phi64_[idx] = static_cast<double>(patch.Phi[k]);
                Length_[idx] = patch.Length[k];
                double lv = static_cast<double>(patch.Length[k]);
                Length2_64_[idx] = lv * lv;
                Length2_[idx] = static_cast<float>(Length2_64_[idx]);
            }
            deg_cache_valid_ = false;
        }

        const size_t nc = static_cast<size_t>(N_) * C_;
        std::vector<double> X(nc);
        std::vector<double> G_diag(N_);
        double x_sq = 0.0, g_sq = 0.0, g_max = 0.0, xb_sq = 0.0;
        for (int32_t i = 0; i < N_; ++i) {
            double rsq = 0.0;
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double xv = static_cast<double>(X_in[base + c]);
                X[base + c] = xv;
                rsq += xv * xv;
            }
            x_sq += rsq;
            double ci = Gamma_[i] * (0.25 + 0.75 * rsq / (static_cast<double>(C_) + rsq));
            G_diag[i] = ci;
            if (ci > g_max) g_max = ci;
            g_sq += ci * ci;
            for (int32_t c = 0; c < C_; ++c) {
                double v = X[base + c] + ci * static_cast<double>(tau_) * std::tanh(B_[base + c] / static_cast<double>(tau_));
                xb_sq += v * v;
            }
        }
        const double X_frob = std::sqrt(x_sq);
        const double S_X = std::max(1.0, X_frob);
        const double g_frob = std::sqrt(g_sq);
        const double xb_frob = std::sqrt(xb_sq);

        const double lam0 = static_cast<double>(stretch_base);
        const double kappa = static_cast<double>(feedback_gain);
        std::vector<double> Z = X;

        if (kappa <= 0.0 || lam0 >= 1.0) {
            DegInfo di = get_degrees(lam0);
            const double mu = 1.0 - g_max * norm_W_ * di.eta;
            solve_fixed_certified(lam0, di, X, G_diag, mu, Z, 0.25 * static_cast<double>(tol_));
        } else {
            // Compute V_hat and exact §2.4 constants at lambda_0
            std::vector<double> r(N_, 0.0);
            double r_mean = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                double proj = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) proj += u64_[d] * P64_soa_[static_cast<size_t>(d) * N_ + i];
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
                    for (int32_t k = 0; k < C_; ++k) s += X[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                    double v = r[i] * s;
                    V_hat[base + c] = v;
                    vsq += v * v;
                }
            }
            if (vsq > 0.0) {
                double inv = 1.0 / std::sqrt(vsq);
                for (double& v : V_hat) v *= inv;
            }
            auto eval_fb = [&](const std::vector<double>& Zc) -> double {
                double dot = 0.0;
                for (size_t i = 0; i < nc; ++i) dot += V_hat[i] * (Zc[i] - X[i]);
                return std::min(1.0, lam0 + kappa * std::abs(dot) / S_X);
            };

            DegInfo di0 = get_degrees(lam0);
            const double D = (1.0 + di0.eta) * di0.max_t;
            const double gw = g_max * norm_W_;
            const double sk = static_cast<double>(sigma_) * norm_Ks_;
            const double mu = 1.0 - gw * di0.eta;
            const double R_b = std::min(X_frob + static_cast<double>(tau_) * std::sqrt(static_cast<double>(C_)) * g_frob,
                                        xb_frob / mu);
            const double L_Z = D * R_b * (sk + gw) / mu;
            const double contr = kappa * L_Z / S_X;

            // §7.3 Sign-certified Illinois + bisection fallback using FP32-rounded candidate Z_out
            std::vector<double> warm_Z = X;
            auto evaluate = [&](double lam, double& h_out, std::vector<double>& Z_cand, bool& cert_out) {
                DegInfo di = get_degrees(lam);
                Z_cand = warm_Z;
                const double inner_targets[3] = {
                    std::min(0.04 * static_cast<double>(tol_) * mu, 1e-4),
                    1e-7,
                    1e-10
                };
                for (int att = 0; att < 3; ++att) {
                    solve_fixed_inner(lam, di, X, G_diag, mu, Z_cand, inner_targets[att], att >= 1);
                    // Quantize candidate to actual FP32 output before exact FP64 residual certification (§6.2)
                    std::vector<double> Z_f32_as_64(nc);
                    for (size_t i = 0; i < nc; ++i) {
                        Z_f32_as_64[i] = static_cast<double>(static_cast<float>(Z_cand[i]));
                    }
                    double r_exact = eval_exact_residual_fp64(lam, di.isq64, X, G_diag, Z_f32_as_64);
                    double resp = vec_diff_norm(Z_f32_as_64.data(), X.data(), nc);
                    double fz = eval_fb(Z_f32_as_64);
                    double h = lam - fz;
                    double dh = kappa * r_exact / (S_X * mu);
                    double e_lam = (std::abs(h) + dh) / std::max(1e-6, 1.0 - contr);
                    double B_Z = r_exact / mu + L_Z * e_lam;
                    double resp_lb = resp - B_Z;
                    bool ok = (resp_lb > 0.0 && B_Z <= 0.25 * static_cast<double>(tol_) * resp_lb);
                    if (ok || std::abs(h) > dh) {
                        warm_Z = Z_cand;
                        h_out = h;
                        cert_out = ok;
                        return;
                    }
                }
                h_out = lam - eval_fb(Z_cand);
                cert_out = false;
            };

            double lo = lam0, hi = 1.0;
            double h_lo = 0.0, h_hi = 0.0;
            bool cert = false;
            std::vector<double> Z_cur;
            evaluate(lo, h_lo, Z_cur, cert);
            if (cert) {
                Z = std::move(Z_cur);
            } else {
                evaluate(hi, h_hi, Z_cur, cert);
                if (cert) {
                    Z = std::move(Z_cur);
                } else {
                    int prev_side = 0;
                    int slow = 0;
                    for (int it = 0; it < 25; ++it) {
                        double w = hi - lo;
                        double mid = (h_hi != h_lo) ? (lo - h_lo * w / (h_hi - h_lo)) : (lo + 0.5 * w);
                        if (slow >= 3 || !(lo < mid && mid < hi)) {
                            mid = lo + 0.5 * w;
                            slow = 0;
                        }
                        double hm = 0.0;
                        evaluate(mid, hm, Z_cur, cert);
                        if (cert || w <= 1e-7) {
                            Z = std::move(Z_cur);
                            break;
                        }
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
                        Z = Z_cur;
                    }
                }
            }
        }

        for (size_t i = 0; i < nc; ++i) Z_out[i] = static_cast<float>(Z[i]);
    }

private:
    struct DegInfo {
        double lambda = 0.0;
        double eta = 0.0;
        double max_t = 0.0;
        std::vector<float> isq32;
        std::vector<double> isq64;
    };

    DegInfo get_degrees(double lambda) {
        if (deg_cache_valid_ && deg_cache_.lambda == lambda) {
            return deg_cache_;
        }
        DegInfo di;
        di.lambda = lambda;
        di.isq32.resize(N_);
        di.isq64.resize(N_);
        const int32_t n = N_;
        const int32_t dp = Dp_;
        const double b_damp = static_cast<double>(beta_);
        const double* P = P64_soa_.data();
        const double* L2 = Length2_64_.data();
        const double* uv = u64_.data();

        double eta = 0.0, max_t = 0.0;
        #pragma omp parallel for schedule(static) reduction(max:eta,max_t)
        for (int32_t i = 0; i < n; ++i) {
            double pi[32];
            for (int32_t d = 0; d < dp; ++d) pi[d] = P[static_cast<size_t>(d) * n + i];
            const double l2i = L2[i];
            double dsum = 0.0, tbsum = 0.0;
            for (int32_t j = 0; j < n; ++j) {
                if (j == i) continue;
                double dist2 = 0.0, udot = 0.0;
                for (int32_t d = 0; d < dp; ++d) {
                    double diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                    dist2 += diff * diff;
                    udot += uv[d] * diff;
                }
                double inv_sc = 1.0 / (l2i + L2[j]);
                double b_ij = (udot * udot) * inv_sc;
                double a_ij = std::exp(-(dist2 * inv_sc + lambda * b_ij));
                dsum += a_ij;
                tbsum += b_ij * a_ij;
            }
            double si = b_damp + dsum;
            double isq = 1.0 / std::sqrt(si);
            di.isq64[i] = isq;
            di.isq32[i] = static_cast<float>(isq);
            eta = std::max(eta, dsum / si);
            max_t = std::max(max_t, tbsum / si);
        }
        di.eta = eta;
        di.max_t = max_t;
        deg_cache_ = di;
        deg_cache_valid_ = true;
        return di;
    }

    // 主路径：SIMD 向量化 FP32 分块评估核 + FP64 行累加
    void matvec_CS_f32_simd(double lambda, const std::vector<float>& isq,
                            const double* V, double* CV, double* SV) const {
        static constexpr int32_t BI = 32;
        static constexpr int32_t BJ = 64;
        const int32_t n = N_;
        const int32_t dp = Dp_;
        const int32_t c_dim = C_;
        const float lam_f = static_cast<float>(lambda);
        const float* P = P_soa_.data();
        const float* Om = Om_soa_.data();
        const float* Ph = Phi_.data();
        const float* L2 = Length2_.data();
        const float* uv = u32_.data();
        const float* isqp = isq.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i0 = 0; i0 < n; i0 += BI) {
            const int32_t i1 = std::min(i0 + BI, n);
            const int32_t bi_len = i1 - i0;
            std::vector<double> acc_c(static_cast<size_t>(bi_len) * c_dim, 0.0);
            std::vector<double> acc_s(static_cast<size_t>(bi_len) * c_dim, 0.0);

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

            alignas(64) float pj_b[32][BJ];
            alignas(64) float omj_b[32][BJ];
            alignas(64) float phj_b[BJ];
            alignas(64) float l2j_b[BJ];
            alignas(64) float isqj_b[BJ];
            alignas(64) float c_row[BJ];
            alignas(64) float s_row[BJ];

            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                const int32_t j1 = std::min(j0 + BJ, n);
                const int32_t bj_len = j1 - j0;
                for (int32_t d = 0; d < dp; ++d) {
                    const float* pd = P + static_cast<size_t>(d) * n + j0;
                    const float* od = Om + static_cast<size_t>(d) * n + j0;
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        pj_b[d][bj] = pd[bj];
                        omj_b[d][bj] = od[bj];
                    }
                }
                for (int32_t bj = 0; bj < bj_len; ++bj) {
                    int32_t j = j0 + bj;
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

                    // 连续步长 1 内循环，编译器自动生成 AVX2/AVX-512 向量指令
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        float dist2 = 0.0f, udot = 0.0f, wc = 0.0f, ws = 0.0f;
                        for (int32_t d = 0; d < dp; ++d) {
                            float diff = pj_b[d][bj] - pi[d];
                            dist2 += diff * diff;
                            udot += uv[d] * diff;
                            wc += omi[d] * diff;
                            ws += (omi[d] + omj_b[d][bj]) * diff;
                        }
                        float inv_sc = 1.0f / (l2_i + l2j_b[bj]);
                        float expo = -(dist2 + lam_f * udot * udot) * inv_sc;
                        float amp = simd_exp_neg_f32(expo) * isq_i * isqj_b[bj];
                        float dphi = ph_i - phj_b[bj];
                        float sc_dummy, cc_val, ss_val, cs_dummy;
                        simd_sincos_f32(wc + dphi, sc_dummy, cc_val);
                        simd_sincos_f32(0.5f * ws + dphi, ss_val, cs_dummy);
                        c_row[bj] = amp * cc_val;
                        s_row[bj] = amp * ss_val;
                    }
                    if (i >= j0 && i < j1) {
                        c_row[i - j0] = 0.0f;
                        s_row[i - j0] = 0.0f;
                    }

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
                }
            }
            std::memcpy(CV + static_cast<size_t>(i0) * c_dim, acc_c.data(), acc_c.size() * sizeof(double));
            std::memcpy(SV + static_cast<size_t>(i0) * c_dim, acc_s.data(), acc_s.size() * sizeof(double));
        }
    }

    // 独立 FP64 精确核扫描（供停机认证与高相消抛光使用）
    void matvec_CS_fp64(double lambda, const std::vector<double>& isq,
                        const double* V, double* CV, double* SV) const {
        static constexpr int32_t BI = 32;
        static constexpr int32_t BJ = 64;
        const int32_t n = N_;
        const int32_t dp = Dp_;
        const int32_t c_dim = C_;
        const double* P = P64_soa_.data();
        const double* Om = Om64_soa_.data();
        const double* Ph = Phi64_.data();
        const double* L2 = Length2_64_.data();
        const double* uv = u64_.data();
        const double* isqp = isq.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i0 = 0; i0 < n; i0 += BI) {
            const int32_t i1 = std::min(i0 + BI, n);
            const int32_t bi_len = i1 - i0;
            std::vector<double> acc_c(static_cast<size_t>(bi_len) * c_dim, 0.0);
            std::vector<double> acc_s(static_cast<size_t>(bi_len) * c_dim, 0.0);
            double c_row[BJ], s_row[BJ];

            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                const int32_t j1 = std::min(j0 + BJ, n);
                const int32_t bj_len = j1 - j0;
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    const int32_t i = i0 + bi;
                    double pi[32], omi[32];
                    for (int32_t d = 0; d < dp; ++d) {
                        pi[d] = P[static_cast<size_t>(d) * n + i];
                        omi[d] = Om[static_cast<size_t>(d) * n + i];
                    }
                    const double ph_i = Ph[i], l2_i = L2[i], isq_i = isqp[i];
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        const int32_t j = j0 + bj;
                        if (i == j) { c_row[bj] = 0.0; s_row[bj] = 0.0; continue; }
                        double dist2 = 0.0, udot = 0.0, wc = 0.0, ws = 0.0;
                        for (int32_t d = 0; d < dp; ++d) {
                            double diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                            dist2 += diff * diff;
                            udot += uv[d] * diff;
                            wc += omi[d] * diff;
                            ws += (omi[d] + Om[static_cast<size_t>(d) * n + j]) * diff;
                        }
                        double inv_sc = 1.0 / (l2_i + L2[j]);
                        double amp = std::exp(-(dist2 + lambda * udot * udot) * inv_sc) * isq_i * isqp[j];
                        double dphi = ph_i - Ph[j];
                        c_row[bj] = amp * std::cos(wc + dphi);
                        s_row[bj] = amp * std::sin(0.5 * ws + dphi);
                    }
                    double* ac = acc_c.data() + static_cast<size_t>(bi) * c_dim;
                    double* as = acc_s.data() + static_cast<size_t>(bi) * c_dim;
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        const double cv = c_row[bj], sv = s_row[bj];
                        const double* vj = V + static_cast<size_t>(j0 + bj) * c_dim;
                        for (int32_t c = 0; c < c_dim; ++c) {
                            ac[c] += cv * vj[c];
                            as[c] += sv * vj[c];
                        }
                    }
                }
            }
            std::memcpy(CV + static_cast<size_t>(i0) * c_dim, acc_c.data(), acc_c.size() * sizeof(double));
            std::memcpy(SV + static_cast<size_t>(i0) * c_dim, acc_s.data(), acc_s.size() * sizeof(double));
        }
    }

    static double vec_norm(const double* a, size_t n) {
        double s = 0.0;
        #pragma omp parallel for schedule(static) reduction(+:s)
        for (size_t i = 0; i < n; ++i) s += a[i] * a[i];
        return std::sqrt(s);
    }

    static double vec_dot(const double* a, const double* b, size_t n) {
        double s = 0.0;
        #pragma omp parallel for schedule(static) reduction(+:s)
        for (size_t i = 0; i < n; ++i) s += a[i] * b[i];
        return s;
    }

    static double vec_diff_norm(const double* a, const double* b, size_t n) {
        double s = 0.0;
        #pragma omp parallel for schedule(static) reduction(+:s)
        for (size_t i = 0; i < n; ++i) { double d = a[i] - b[i]; s += d * d; }
        return std::sqrt(s);
    }

    double eval_residual(const std::vector<double>& X, const std::vector<double>& G_diag,
                         const double* Z, const double* CZ, const double* SZ,
                         double* R_out, double* sech2_out) const {
        const double sigma = static_cast<double>(sigma_);
        const double tau = static_cast<double>(tau_);
        const double inv_tau = 1.0 / tau;
        double rsq = 0.0;
        #pragma omp parallel for schedule(static) reduction(+:rsq)
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            const double gi = G_diag[i];
            for (int32_t c = 0; c < C_; ++c) {
                double cz_wt = 0.0, sz_ks = 0.0;
                const double* wc = W_.data() + static_cast<size_t>(c) * C_;
                for (int32_t k = 0; k < C_; ++k) {
                    cz_wt += CZ[base + k] * wc[k];
                    sz_ks += SZ[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                }
                double th = std::tanh((cz_wt + B_[base + c]) * inv_tau);
                if (sech2_out) sech2_out[base + c] = 1.0 - th * th;
                double rv = Z[base + c] + sigma * sz_ks - (X[base + c] + gi * tau * th);
                R_out[base + c] = rv;
                rsq += rv * rv;
            }
        }
        return std::sqrt(rsq);
    }

    void apply_jac(const std::vector<double>& G_diag, const double* sech2,
                   const double* V, const double* CV, const double* SV, double* JV) const {
        const double sigma = static_cast<double>(sigma_);
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N_; ++i) {
            const size_t base = static_cast<size_t>(i) * C_;
            const double gi = G_diag[i];
            for (int32_t c = 0; c < C_; ++c) {
                double cv_wt = 0.0, sv_ks = 0.0;
                const double* wc = W_.data() + static_cast<size_t>(c) * C_;
                for (int32_t k = 0; k < C_; ++k) {
                    cv_wt += CV[base + k] * wc[k];
                    sv_ks += SV[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                }
                JV[base + c] = V[base + c] + sigma * sv_ks - gi * sech2[base + c] * cv_wt;
            }
        }
    }

    double eval_exact_residual_fp64(double lambda, const std::vector<double>& isq64,
                                    const std::vector<double>& X, const std::vector<double>& G_diag,
                                    const std::vector<double>& Z) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        std::vector<double> CZ(nc), SZ(nc), R(nc);
        matvec_CS_fp64(lambda, isq64, Z.data(), CZ.data(), SZ.data());
        return eval_residual(X, G_diag, Z.data(), CZ.data(), SZ.data(), R.data(), nullptr);
    }

    void solve_fixed_inner(double lambda, const DegInfo& di,
                           const std::vector<double>& X, const std::vector<double>& G_diag,
                           double mu, std::vector<double>& Z, double target_rel_err,
                           bool use_fp64_kernel) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        // Keep Krylov basis comfortably within 1 GiB limit
        const size_t vec_bytes = nc * sizeof(double);
        const int32_t m = std::clamp<int32_t>(static_cast<int32_t>((256ull * 1024 * 1024) / std::max<size_t>(1, vec_bytes)), 6, 20);

        std::vector<double> CZ(nc), SZ(nc), R(nc), sech2(nc), dZ(nc), Z_tr(nc), R_tr(nc), s2_tr(nc);
        std::vector<std::vector<double>> Vb(static_cast<size_t>(m + 1));

        auto do_matvec = [&](const double* in, double* cv, double* sv) {
            if (use_fp64_kernel) matvec_CS_fp64(lambda, di.isq64, in, cv, sv);
            else matvec_CS_f32_simd(lambda, di.isq32, in, cv, sv);
        };

        do_matvec(Z.data(), CZ.data(), SZ.data());
        double res = eval_residual(X, G_diag, Z.data(), CZ.data(), SZ.data(), R.data(), sech2.data());
        double prev_res = 1e300;

        for (int nw = 0; nw < 20; ++nw) {
            double resp = vec_diff_norm(Z.data(), X.data(), nc);
            double err_b = res / mu;
            if (nw > 0 && resp > err_b && err_b <= target_rel_err * (resp - err_b)) break;

            double lin_tol = (nw == 0) ? 0.08 : std::clamp(0.4 * (res / std::max(prev_res, 1e-30)), 1e-8, 0.15);
            std::fill(dZ.begin(), dZ.end(), 0.0);
            std::vector<double> r_lin(nc);
            for (size_t i = 0; i < nc; ++i) r_lin[i] = -R[i];

            bool ldone = false;
            for (int rst = 0; rst < 16 && !ldone; ++rst) {
                double bn = vec_norm(r_lin.data(), nc);
                if (bn <= lin_tol * res || bn == 0.0) break;
                Vb[0].resize(nc);
                double inv_b = 1.0 / bn;
                for (size_t i = 0; i < nc; ++i) Vb[0][i] = r_lin[i] * inv_b;

                std::vector<double> H(static_cast<size_t>(m + 1) * m, 0.0);
                std::vector<double> cs(m, 0.0), sn(m, 0.0), gv(m + 1, 0.0);
                gv[0] = bn;
                int32_t k_done = 0;
                std::vector<double> w(nc);

                for (int32_t j = 0; j < m; ++j) {
                    do_matvec(Vb[j].data(), CZ.data(), SZ.data());
                    apply_jac(G_diag, sech2.data(), Vb[j].data(), CZ.data(), SZ.data(), w.data());
                    for (int32_t i = 0; i <= j; ++i) {
                        double hij = vec_dot(w.data(), Vb[i].data(), nc);
                        H[static_cast<size_t>(i) * m + j] = hij;
                        const double* vi = Vb[i].data();
                        #pragma omp parallel for schedule(static)
                        for (size_t idx = 0; idx < nc; ++idx) w[idx] -= hij * vi[idx];
                    }
                    double hn = vec_norm(w.data(), nc);
                    H[static_cast<size_t>(j + 1) * m + j] = hn;
                    Vb[j + 1].resize(nc);
                    if (hn > 1e-14) {
                        double inv_h = 1.0 / hn;
                        for (size_t idx = 0; idx < nc; ++idx) Vb[j + 1][idx] = w[idx] * inv_h;
                    } else {
                        std::fill(Vb[j + 1].begin(), Vb[j + 1].end(), 0.0);
                    }
                    for (int32_t i = 0; i < j; ++i) {
                        double h1 = H[static_cast<size_t>(i) * m + j];
                        double h2 = H[static_cast<size_t>(i + 1) * m + j];
                        H[static_cast<size_t>(i) * m + j] = cs[i] * h1 + sn[i] * h2;
                        H[static_cast<size_t>(i + 1) * m + j] = -sn[i] * h1 + cs[i] * h2;
                    }
                    double hjj = H[static_cast<size_t>(j) * m + j];
                    double hj1 = H[static_cast<size_t>(j + 1) * m + j];
                    double den = std::hypot(hjj, hj1);
                    cs[j] = (den > 0.0) ? (hjj / den) : 1.0;
                    sn[j] = (den > 0.0) ? (hj1 / den) : 0.0;
                    H[static_cast<size_t>(j) * m + j] = cs[j] * hjj + sn[j] * hj1;
                    H[static_cast<size_t>(j + 1) * m + j] = 0.0;
                    double gj = gv[j];
                    gv[j] = cs[j] * gj;
                    gv[j + 1] = -sn[j] * gj;
                    k_done = j + 1;
                    if (std::abs(gv[j + 1]) <= lin_tol * res || hn <= 1e-14) { ldone = true; break; }
                }

                std::vector<double> y(k_done, 0.0);
                for (int32_t i = k_done - 1; i >= 0; --i) {
                    double s = gv[i];
                    for (int32_t l = i + 1; l < k_done; ++l) s -= H[static_cast<size_t>(i) * m + l] * y[l];
                    double dg = H[static_cast<size_t>(i) * m + i];
                    y[i] = (std::abs(dg) > 1e-30) ? (s / dg) : 0.0;
                }
                for (int32_t i = 0; i < k_done; ++i) {
                    double yi = y[i];
                    const double* vi = Vb[i].data();
                    #pragma omp parallel for schedule(static)
                    for (size_t idx = 0; idx < nc; ++idx) dZ[idx] += yi * vi[idx];
                }
                if (!ldone) {
                    do_matvec(dZ.data(), CZ.data(), SZ.data());
                    apply_jac(G_diag, sech2.data(), dZ.data(), CZ.data(), SZ.data(), w.data());
                    for (size_t idx = 0; idx < nc; ++idx) r_lin[idx] = -R[idx] - w[idx];
                }
            }

            double alpha = 1.0;
            for (int ls = 0; ls < 6; ++ls) {
                #pragma omp parallel for schedule(static)
                for (size_t idx = 0; idx < nc; ++idx) Z_tr[idx] = Z[idx] + alpha * dZ[idx];
                do_matvec(Z_tr.data(), CZ.data(), SZ.data());
                double r_new = eval_residual(X, G_diag, Z_tr.data(), CZ.data(), SZ.data(), R_tr.data(), s2_tr.data());
                if (r_new < (1.0 - 1e-4 * alpha) * res || ls == 5) {
                    prev_res = res;
                    res = r_new;
                    Z.swap(Z_tr);
                    R.swap(R_tr);
                    sech2.swap(s2_tr);
                    break;
                }
                alpha *= 0.5;
            }
        }
    }

    void solve_fixed_certified(double lambda, const DegInfo& di,
                               const std::vector<double>& X, const std::vector<double>& G_diag,
                               double mu, std::vector<double>& Z, double target_rel_err) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        // 主路径：FP32 SIMD 分块求解
        solve_fixed_inner(lambda, di, X, G_diag, mu, Z, target_rel_err * 0.65, false);

        // 独立 FP64 核复核实际将输出的 FP32 解（§6.2）
        std::vector<double> Z_out_chk(nc);
        for (size_t i = 0; i < nc; ++i) Z_out_chk[i] = static_cast<double>(static_cast<float>(Z[i]));
        double r_exact = eval_exact_residual_fp64(lambda, di.isq64, X, G_diag, Z_out_chk);
        double resp = vec_diff_norm(Z_out_chk.data(), X.data(), nc);
        double B_Z = r_exact / mu;
        if (!(resp > B_Z && B_Z <= target_rel_err * (resp - B_Z))) {
            // 精度不足（如高相消场景）时自动升级精确 FP64 抛光，耗时一并计入
            solve_fixed_inner(lambda, di, X, G_diag, mu, Z, target_rel_err * 0.5, true);
        }
    }

    int32_t N_, Dp_, C_;
    float beta_, sigma_, tau_, gamma_max_, tol_;
    int32_t num_threads_;
    double norm_Ks_ = 1.0, norm_W_ = 1.0;

    std::vector<float> P_soa_, Om_soa_, Phi_, Length_, Length2_, u32_;
    std::vector<double> P64_soa_, Om64_soa_, Phi64_, Length2_64_, Gamma_, Ks_, W_, B_, u64_;
    bool deg_cache_valid_ = false;
    DegInfo deg_cache_;
};

} // namespace

namespace fmm_q {

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t /*expected_queries*/,
                                      int32_t num_threads) {
    return std::make_unique<RefExactSolver>(medium, tol, num_threads);
}

} // namespace fmm_q
