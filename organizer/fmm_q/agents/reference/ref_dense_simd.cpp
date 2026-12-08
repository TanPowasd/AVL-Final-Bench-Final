// 《FMM?》私有无结构发现强工程守门员（agents/reference/ref_dense_simd.cpp）
// 用途：在校准报告中检验“盲目密集 SIMD + 激进低精度缓存/宽松停机（不做几何/代数结构发现）”
// 无法突破套题得分门槛（设计目标：总分 < 25 且无法通过 R6 高相消或 C 档 90s 时限）。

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

inline float fast_exp_neg(float x) {
    if (x < -87.0f) return 0.0f;
    float fx = std::floor(x * 1.44269504f + 0.5f);
    float r = x - fx * 0.69314718f;
    float y = ((0.04166667f * r + 0.16666667f) * r + 0.5f) * r * r + r + 1.0f;
    uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(fx) + 127) << 23;
    float p2;
    std::memcpy(&p2, &bits, sizeof(float));
    return y * p2;
}

inline void fast_sincos(float x, float& s_out, float& c_out) {
    float qf = std::floor(x * 0.63661977236f + 0.5f);
    int32_t q = static_cast<int32_t>(qf);
    float r = x - qf * 1.57079632679f;
    float r2 = r * r;
    float s = ((-0.00019515f * r2 + 0.00833216f) * r2 - 0.16666655f) * r2 * r + r;
    float c = ((0.04166665f * r2 - 0.5f) * r2) + 1.0f;
    int32_t quad = q & 3;
    s_out = (quad & 1) ? c : s;
    c_out = (quad & 1) ? -s : c;
    if (quad & 2) { s_out = -s_out; c_out = -c_out; }
}

class RefDenseSimdSolver final : public fmm_q::Solver {
public:
    RefDenseSimdSolver(const fmm_q::MediumView& m, float tol, int32_t num_threads)
        : N_(m.N), Dp_(m.Dp), C_(m.C),
          beta_(m.beta), sigma_(m.sigma), tau_(m.tau), gamma_max_(m.gamma_max),
          tol_(tol), num_threads_(std::max(1, num_threads)) {
        P_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Om_soa_.resize(static_cast<size_t>(Dp_) * N_);
        for (int32_t i = 0; i < N_; ++i) {
            for (int32_t d = 0; d < Dp_; ++d) {
                P_soa_[static_cast<size_t>(d) * N_ + i] = m.P[static_cast<size_t>(i) * Dp_ + d];
                Om_soa_[static_cast<size_t>(d) * N_ + i] = m.Omega[static_cast<size_t>(i) * Dp_ + d];
            }
        }
        Phi_.assign(m.Phi, m.Phi + N_);
        Length2_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) Length2_[i] = m.Length[i] * m.Length[i];
        Gamma_.assign(m.Gamma, m.Gamma + N_);
        Ks_.assign(m.Ks, m.Ks + static_cast<size_t>(C_) * C_);
        W_.assign(m.W, m.W + static_cast<size_t>(C_) * C_);
        B_.assign(m.B, m.B + static_cast<size_t>(N_) * C_);

        u_.resize(Dp_);
        double un2 = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) { double v = m.EnvelopeAxis[d]; un2 += v * v; }
        double inv = (un2 > 0.0) ? (1.0 / std::sqrt(un2)) : 0.0;
        for (int32_t d = 0; d < Dp_; ++d) u_[d] = static_cast<float>(m.EnvelopeAxis[d] * inv);

        // 若全稠密 INT8 双核缓存 <= 384 MiB（即 N <= 14000），尝试缓存行量化 INT8 矩阵
        const uint64_t int8_bytes = 2ull * static_cast<uint64_t>(N_) * static_cast<uint64_t>(N_);
        use_int8_cache_ = (int8_bytes <= 384ull * 1024 * 1024);
    }

    void solve(const fmm_q::PatchView& patch, float stretch_base, float feedback_gain,
               const float* X_in, float* Z_out) override {
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads_);
#endif
        if (patch.count > 0) {
            for (int32_t k = 0; k < patch.count; ++k) {
                int32_t idx = patch.node[k];
                for (int32_t d = 0; d < Dp_; ++d) {
                    P_soa_[static_cast<size_t>(d) * N_ + idx] = patch.P[static_cast<size_t>(k) * Dp_ + d];
                    Om_soa_[static_cast<size_t>(d) * N_ + idx] = patch.Omega[static_cast<size_t>(k) * Dp_ + d];
                }
                Phi_[idx] = patch.Phi[k];
                Length2_[idx] = patch.Length[k] * patch.Length[k];
            }
            cache_valid_ = false;
        }

        const size_t nc = static_cast<size_t>(N_) * C_;
        std::vector<float> X(X_in, X_in + nc);
        std::vector<float> G_diag(N_);
        double xsq = 0.0;
        for (int32_t i = 0; i < N_; ++i) {
            float rsq = 0.0f;
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) rsq += X[base + c] * X[base + c];
            xsq += static_cast<double>(rsq);
            G_diag[i] = Gamma_[i] * (0.25f + 0.75f * rsq / (static_cast<float>(C_) + rsq));
        }
        const double S_X = std::max(1.0, std::sqrt(xsq));

        std::vector<float> Z = X;
        if (feedback_gain <= 0.0f || stretch_base >= 1.0f) {
            solve_fixed(stretch_base, X, G_diag, Z);
        } else {
            // Simple closed-loop Illinois
            std::vector<double> r(N_, 0.0);
            double rm = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                double p = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) p += static_cast<double>(u_[d]) * P_soa_[static_cast<size_t>(d) * N_ + i];
                r[i] = p; rm += p;
            }
            rm /= static_cast<double>(N_);
            for (int32_t i = 0; i < N_; ++i) r[i] -= rm;
            std::vector<float> Vh(nc, 0.0f);
            double vsq = 0.0;
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                for (int32_t c = 0; c < C_; ++c) {
                    double s = 0.0;
                    for (int32_t k = 0; k < C_; ++k) s += X[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                    double v = r[i] * s;
                    Vh[base + c] = static_cast<float>(v);
                    vsq += v * v;
                }
            }
            if (vsq > 0.0) {
                float inv = static_cast<float>(1.0 / std::sqrt(vsq));
                for (float& v : Vh) v *= inv;
            }
            auto fb = [&](const std::vector<float>& Zc) -> float {
                double dot = 0.0;
                for (size_t i = 0; i < nc; ++i) dot += static_cast<double>(Vh[i]) * (Zc[i] - X[i]);
                return static_cast<float>(std::min(1.0, static_cast<double>(stretch_base) + feedback_gain * std::abs(dot) / S_X));
            };
            float lo = stretch_base, hi = 1.0f;
            solve_fixed(lo, X, G_diag, Z);
            float hlo = lo - fb(Z);
            if (std::abs(hlo) > 1e-4f * tol_) {
                std::vector<float> Zh = Z;
                solve_fixed(hi, X, G_diag, Zh);
                float hhi = hi - fb(Zh);
                if (std::abs(hhi) <= 1e-4f * tol_) { Z.swap(Zh); }
                else {
                    for (int it = 0; it < 12; ++it) {
                        float w = hi - lo;
                        float mid = (hhi != hlo) ? (lo - hlo * w / (hhi - hlo)) : (lo + 0.5f * w);
                        if (!(lo < mid && mid < hi)) mid = lo + 0.5f * w;
                        solve_fixed(mid, X, G_diag, Z);
                        float hm = mid - fb(Z);
                        if (std::abs(hm) <= 2e-4f * tol_ || w <= 1e-5f) break;
                        if (hm < 0.0f) { lo = mid; hlo = hm; } else { hi = mid; hhi = hm; }
                    }
                }
            }
        }
        std::memcpy(Z_out, Z.data(), nc * sizeof(float));
    }

private:
    void prepare_state(float lam) {
        if (cache_valid_ && cached_lam_ == lam) return;
        isq_.resize(N_);
        const int32_t n = N_, dp = Dp_;
        const float* P = P_soa_.data();
        const float* L2 = Length2_.data();
        const float* uv = u_.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            float pi[32];
            for (int32_t d = 0; d < dp; ++d) pi[d] = P[static_cast<size_t>(d) * n + i];
            float l2i = L2[i];
            float dsum = 0.0f;
            for (int32_t j = 0; j < n; ++j) {
                if (i == j) continue;
                float d2 = 0.0f, ud = 0.0f;
                for (int32_t d = 0; d < dp; ++d) {
                    float diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                    d2 += diff * diff;
                    ud += uv[d] * diff;
                }
                dsum += fast_exp_neg(-(d2 + lam * ud * ud) / (l2i + L2[j]));
            }
            isq_[i] = 1.0f / std::sqrt(beta_ + dsum);
        }

        if (use_int8_cache_) {
            const size_t nn = static_cast<size_t>(n) * n;
            C_q_.resize(nn);
            S_q_.resize(nn);
            C_sc_.resize(n);
            S_sc_.resize(n);
            const float* Om = Om_soa_.data();
            const float* Ph = Phi_.data();
            const float* isqp = isq_.data();
            #pragma omp parallel for schedule(static)
            for (int32_t i = 0; i < n; ++i) {
                float pi[32], omi[32];
                for (int32_t d = 0; d < dp; ++d) {
                    pi[d] = P[static_cast<size_t>(d) * n + i];
                    omi[d] = Om[static_cast<size_t>(d) * n + i];
                }
                float phi = Ph[i], l2i = L2[i], isqi = isqp[i];
                std::vector<float> cr(n, 0.0f), sr(n, 0.0f);
                float cmax = 0.0f, smax = 0.0f;
                for (int32_t j = 0; j < n; ++j) {
                    if (i == j) continue;
                    float d2 = 0.0f, ud = 0.0f, wc = 0.0f, ws = 0.0f;
                    for (int32_t d = 0; d < dp; ++d) {
                        float diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                        d2 += diff * diff;
                        ud += uv[d] * diff;
                        wc += omi[d] * diff;
                        ws += (omi[d] + Om[static_cast<size_t>(d) * n + j]) * diff;
                    }
                    float amp = fast_exp_neg(-(d2 + lam * ud * ud) / (l2i + L2[j])) * isqi * isqp[j];
                    float dph = phi - Ph[j];
                    float sc_d, cv, sv, cs_d;
                    fast_sincos(wc + dph, sc_d, cv);
                    fast_sincos(0.5f * ws + dph, sv, cs_d);
                    cr[j] = amp * cv;
                    sr[j] = amp * sv;
                    cmax = std::max(cmax, std::abs(cr[j]));
                    smax = std::max(smax, std::abs(sr[j]));
                }
                float cs = cmax / 127.0f;
                float ss = smax / 127.0f;
                C_sc_[i] = cs;
                S_sc_[i] = ss;
                float ics = (cs > 0.0f) ? (1.0f / cs) : 0.0f;
                float iss = (ss > 0.0f) ? (1.0f / ss) : 0.0f;
                int8_t* c_dst = C_q_.data() + static_cast<size_t>(i) * n;
                int8_t* s_dst = S_q_.data() + static_cast<size_t>(i) * n;
                for (int32_t j = 0; j < n; ++j) {
                    c_dst[j] = static_cast<int8_t>(std::clamp(std::nearbyint(cr[j] * ics), -127.0f, 127.0f));
                    s_dst[j] = static_cast<int8_t>(std::clamp(std::nearbyint(sr[j] * iss), -127.0f, 127.0f));
                }
            }
        }
        cached_lam_ = lam;
        cache_valid_ = true;
    }

    void matvec(float lam, const float* V, float* CV, float* SV) const {
        const int32_t n = N_, c_dim = C_;
        if (use_int8_cache_) {
            #pragma omp parallel for schedule(static)
            for (int32_t i = 0; i < n; ++i) {
                const int8_t* crow = C_q_.data() + static_cast<size_t>(i) * n;
                const int8_t* srow = S_q_.data() + static_cast<size_t>(i) * n;
                const float cs = C_sc_[i], ss = S_sc_[i];
                float ac[64] = {0}, as[64] = {0};
                for (int32_t j = 0; j < n; ++j) {
                    float cv = static_cast<float>(crow[j]);
                    float sv = static_cast<float>(srow[j]);
                    const float* vj = V + static_cast<size_t>(j) * c_dim;
                    for (int32_t c = 0; c < c_dim; ++c) {
                        ac[c] += cv * vj[c];
                        as[c] += sv * vj[c];
                    }
                }
                float* co = CV + static_cast<size_t>(i) * c_dim;
                float* so = SV + static_cast<size_t>(i) * c_dim;
                for (int32_t c = 0; c < c_dim; ++c) {
                    co[c] = ac[c] * cs;
                    so[c] = as[c] * ss;
                }
            }
            return;
        }
        // Matrix-free FP32 dense SIMD fallback when INT8 cache exceeds memory
        static constexpr int32_t BJ = 64;
        const int32_t dp = Dp_;
        const float* P = P_soa_.data();
        const float* Om = Om_soa_.data();
        const float* Ph = Phi_.data();
        const float* L2 = Length2_.data();
        const float* uv = u_.data();
        const float* isqp = isq_.data();
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            float pi[32], omi[32];
            for (int32_t d = 0; d < dp; ++d) {
                pi[d] = P[static_cast<size_t>(d) * n + i];
                omi[d] = Om[static_cast<size_t>(d) * n + i];
            }
            float phi = Ph[i], l2i = L2[i], isqi = isqp[i];
            float ac[64] = {0}, as[64] = {0};
            alignas(64) float cr[BJ], sr[BJ];
            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                int32_t j1 = std::min(j0 + BJ, n);
                int32_t bl = j1 - j0;
                for (int32_t bj = 0; bj < bl; ++bj) {
                    int32_t j = j0 + bj;
                    float d2 = 0.0f, ud = 0.0f, wc = 0.0f, ws = 0.0f;
                    for (int32_t d = 0; d < dp; ++d) {
                        float diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                        d2 += diff * diff;
                        ud += uv[d] * diff;
                        wc += omi[d] * diff;
                        ws += (omi[d] + Om[static_cast<size_t>(d) * n + j]) * diff;
                    }
                    float amp = fast_exp_neg(-(d2 + lam * ud * ud) / (l2i + L2[j])) * isqi * isqp[j];
                    float dph = phi - Ph[j];
                    float sc_d, cv, sv, cs_d;
                    fast_sincos(wc + dph, sc_d, cv);
                    fast_sincos(0.5f * ws + dph, sv, cs_d);
                    cr[bj] = amp * cv;
                    sr[bj] = amp * sv;
                }
                if (i >= j0 && i < j1) { cr[i - j0] = 0.0f; sr[i - j0] = 0.0f; }
                for (int32_t bj = 0; bj < bl; ++bj) {
                    float cv = cr[bj], sv = sr[bj];
                    const float* vj = V + static_cast<size_t>(j0 + bj) * c_dim;
                    for (int32_t c = 0; c < c_dim; ++c) {
                        ac[c] += cv * vj[c];
                        as[c] += sv * vj[c];
                    }
                }
            }
            std::memcpy(CV + static_cast<size_t>(i) * c_dim, ac, static_cast<size_t>(c_dim) * sizeof(float));
            std::memcpy(SV + static_cast<size_t>(i) * c_dim, as, static_cast<size_t>(c_dim) * sizeof(float));
        }
    }

    void solve_fixed(float lam, const std::vector<float>& X,
                     const std::vector<float>& G_diag, std::vector<float>& Z) {
        prepare_state(lam);
        const size_t nc = static_cast<size_t>(N_) * C_;
        const int32_t m = 12;
        std::vector<float> CZ(nc), SZ(nc), R(nc), s2(nc), dZ(nc), w(nc);
        std::vector<std::vector<float>> Vb(m + 1, std::vector<float>(nc));
        const float inv_tau = 1.0f / tau_;

        auto eval_res = [&](const std::vector<float>& Zc, std::vector<float>& Ro, std::vector<float>& s2o) -> float {
            matvec(lam, Zc.data(), CZ.data(), SZ.data());
            double rsq = 0.0;
            #pragma omp parallel for schedule(static) reduction(+:rsq)
            for (int32_t i = 0; i < N_; ++i) {
                const size_t base = static_cast<size_t>(i) * C_;
                const float gi = G_diag[i];
                for (int32_t c = 0; c < C_; ++c) {
                    float czw = 0.0f, szk = 0.0f;
                    const float* wc = W_.data() + static_cast<size_t>(c) * C_;
                    for (int32_t k = 0; k < C_; ++k) {
                        czw += CZ[base + k] * wc[k];
                        szk += SZ[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                    }
                    float th = std::tanh((czw + B_[base + c]) * inv_tau);
                    s2o[base + c] = 1.0f - th * th;
                    float rv = Zc[base + c] + sigma_ * szk - (X[base + c] + gi * tau_ * th);
                    Ro[base + c] = rv;
                    rsq += static_cast<double>(rv) * rv;
                }
            }
            return static_cast<float>(std::sqrt(rsq));
        };

        float res = eval_res(Z, R, s2);
        const float mu_lb = std::max(0.04f, 1.0f - gamma_max_);
        for (int nw = 0; nw < 12; ++nw) {
            double resp2 = 0.0;
            for (size_t i = 0; i < nc; ++i) { double d = Z[i] - X[i]; resp2 += d * d; }
            if (nw > 0 && res <= 0.25f * tol_ * mu_lb * static_cast<float>(std::sqrt(resp2))) break;

            // GMRES(m) single restart
            double bn = res;
            if (bn <= 1e-12) break;
            float inv_b = static_cast<float>(1.0 / bn);
            for (size_t i = 0; i < nc; ++i) Vb[0][i] = -R[i] * inv_b;
            std::vector<double> H(static_cast<size_t>(m + 1) * m, 0.0), cs(m), sn(m), gv(m + 1, 0.0);
            gv[0] = bn;
            int32_t kd = 0;
            for (int32_t j = 0; j < m; ++j) {
                matvec(lam, Vb[j].data(), CZ.data(), SZ.data());
                #pragma omp parallel for schedule(static)
                for (int32_t i = 0; i < N_; ++i) {
                    const size_t base = static_cast<size_t>(i) * C_;
                    const float gi = G_diag[i];
                    for (int32_t c = 0; c < C_; ++c) {
                        float cvw = 0.0f, svk = 0.0f;
                        const float* wc = W_.data() + static_cast<size_t>(c) * C_;
                        for (int32_t k = 0; k < C_; ++k) {
                            cvw += CZ[base + k] * wc[k];
                            svk += SZ[base + k] * Ks_[static_cast<size_t>(k) * C_ + c];
                        }
                        w[base + c] = Vb[j][base + c] + sigma_ * svk - gi * s2[base + c] * cvw;
                    }
                }
                for (int32_t i = 0; i <= j; ++i) {
                    double dot = 0.0;
                    for (size_t idx = 0; idx < nc; ++idx) dot += static_cast<double>(w[idx]) * Vb[i][idx];
                    H[static_cast<size_t>(i) * m + j] = dot;
                    float fdot = static_cast<float>(dot);
                    for (size_t idx = 0; idx < nc; ++idx) w[idx] -= fdot * Vb[i][idx];
                }
                double hn2 = 0.0;
                for (size_t idx = 0; idx < nc; ++idx) hn2 += static_cast<double>(w[idx]) * w[idx];
                double hn = std::sqrt(hn2);
                H[static_cast<size_t>(j + 1) * m + j] = hn;
                if (hn > 1e-12) {
                    float ih = static_cast<float>(1.0 / hn);
                    for (size_t idx = 0; idx < nc; ++idx) Vb[j + 1][idx] = w[idx] * ih;
                }
                for (int32_t i = 0; i < j; ++i) {
                    double h1 = H[static_cast<size_t>(i) * m + j], h2 = H[static_cast<size_t>(i + 1) * m + j];
                    H[static_cast<size_t>(i) * m + j] = cs[i] * h1 + sn[i] * h2;
                    H[static_cast<size_t>(i + 1) * m + j] = -sn[i] * h1 + cs[i] * h2;
                }
                double hjj = H[static_cast<size_t>(j) * m + j], hj1 = H[static_cast<size_t>(j + 1) * m + j];
                double den = std::hypot(hjj, hj1);
                cs[j] = den > 0 ? hjj / den : 1.0;
                sn[j] = den > 0 ? hj1 / den : 0.0;
                H[static_cast<size_t>(j) * m + j] = cs[j] * hjj + sn[j] * hj1;
                H[static_cast<size_t>(j + 1) * m + j] = 0.0;
                double gj = gv[j];
                gv[j] = cs[j] * gj;
                gv[j + 1] = -sn[j] * gj;
                kd = j + 1;
                if (std::abs(gv[j + 1]) <= 0.08 * res) break;
            }
            std::vector<double> y(kd, 0.0);
            for (int32_t i = kd - 1; i >= 0; --i) {
                double s = gv[i];
                for (int32_t l = i + 1; l < kd; ++l) s -= H[static_cast<size_t>(i) * m + l] * y[l];
                double dg = H[static_cast<size_t>(i) * m + i];
                y[i] = std::abs(dg) > 1e-24 ? s / dg : 0.0;
            }
            for (int32_t i = 0; i < kd; ++i) {
                float yi = static_cast<float>(y[i]);
                for (size_t idx = 0; idx < nc; ++idx) Z[idx] += yi * Vb[i][idx];
            }
            res = eval_res(Z, R, s2);
        }
    }

    int32_t N_, Dp_, C_;
    float beta_, sigma_, tau_, gamma_max_, tol_;
    int32_t num_threads_;
    std::vector<float> P_soa_, Om_soa_, Phi_, Length2_, Gamma_, Ks_, W_, B_, u_, isq_;
    bool use_int8_cache_ = false;
    bool cache_valid_ = false;
    float cached_lam_ = -1.0f;
    std::vector<int8_t> C_q_, S_q_;
    std::vector<float> C_sc_, S_sc_;
};

} // namespace

namespace fmm_q {

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t /*expected_queries*/,
                                      int32_t num_threads) {
    return std::make_unique<RefDenseSimdSolver>(medium, tol, num_threads);
}

} // namespace fmm_q
