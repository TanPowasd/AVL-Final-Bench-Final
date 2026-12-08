// 《FMM?》私有强算法参考实现（agents/reference/ref_strong.cpp）
// 纯数据驱动在线结构探针（零硬编码体制标签，严格满足匿名化/旋转/平移/置换/共轭不变性）：
//   1. MODE_CSR_HUB      : Hub 剥离 + KD 树包围球剪枝 + 行级 CSR 精确稀疏缓存（高相消自动升 FP64 + §7.1 局部补丁增量更新）
//   2. MODE_DEMOD_QR     : 双重相位解调（剥离 Phi 与中心化自啁啾 <omega, p-p_bar>）+ 正交化过采样 RRQR 伪骨架低秩分解
//                          （C = Re(e^{i psi} Q_C B_C e^{-i phi}) - diag(1/s), S = Im(e^{i theta} Q_S H_S Q_S^H e^{-i theta}) 严格反对称）
//   3. MODE_DENSE_CACHE  : 预算内（<=384 MiB）AVX2 预计算 FP32 稠密缓存 + 分块 GEMV
//   4. MODE_DENSE_MF     : 大规模高维不可压缩核心 -> 零竞争 AVX2 4×64 分块无矩阵微核

#include "fmm_q.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <numeric>
#include <vector>

#if defined(__AVX2__)
#include <immintrin.h>
#endif

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

struct Cpx {
    double re = 0.0;
    double im = 0.0;
    inline Cpx operator+(const Cpx& o) const { return {re + o.re, im + o.im}; }
    inline Cpx operator-(const Cpx& o) const { return {re - o.re, im - o.im}; }
    inline Cpx operator-() const { return {-re, -im}; }
    inline Cpx operator*(const Cpx& o) const { return {re * o.re - im * o.im, re * o.im + im * o.re}; }
    inline Cpx operator*(double s) const { return {re * s, im * s}; }
    inline Cpx& operator+=(const Cpx& o) { re += o.re; im += o.im; return *this; }
    inline Cpx& operator-=(const Cpx& o) { re -= o.re; im -= o.im; return *this; }
    inline Cpx conj() const { return {re, -im}; }
    inline double norm2() const { return re * re + im * im; }
    inline double abs() const { return std::hypot(re, im); }
};

inline Cpx cpx_div(const Cpx& a, const Cpx& b) {
    const double d = b.norm2();
    if (d <= 1e-300) return {0.0, 0.0};
    return {(a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d};
}

inline float simd_exp_neg_f32(float x) {
    if (x < -87.0f) return 0.0f;
    constexpr float kLog2e = 1.4426950408889634f;
    constexpr float kLn2Hi = 0.693359375f;
    constexpr float kLn2Lo = -2.12194440e-4f;
    float fx = std::floor(x * kLog2e + 0.5f);
    float r = (x - fx * kLn2Hi) - fx * kLn2Lo;
    float y = 1.9875691500e-4f;
    y = y * r + 1.3981999507e-3f;
    y = y * r + 8.3334519073e-3f;
    y = y * r + 4.1665795894e-2f;
    y = y * r + 1.6666665459e-1f;
    y = y * r + 5.0000001201e-1f;
    y = y * r * r + r + 1.0f;
    uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(fx) + 127) << 23;
    float p2;
    std::memcpy(&p2, &bits, sizeof(float));
    return y * p2;
}

inline void simd_sincos_f32(float x, float& s_out, float& c_out) {
    constexpr float kInvTwoPi = 0.15915494309189535f;
    constexpr float kTwoPiHi  = 6.28125f;
    constexpr float kTwoPiMid = 1.9353071795864769e-3f;
    constexpr float kTwoPiLo  = 2.6606498924212979e-7f;
    constexpr float kInvPi2   = 0.6366197723675814f;
    constexpr float kPi2Hi    = 1.5703125f;
    constexpr float kPi2Lo    = 4.83826794897e-4f;
    float n2pi = std::floor(x * kInvTwoPi + 0.5f);
    float xr = ((x - n2pi * kTwoPiHi) - n2pi * kTwoPiMid) - n2pi * kTwoPiLo;
    float qf = std::floor(xr * kInvPi2 + 0.5f);
    int32_t q = static_cast<int32_t>(qf);
    float r = (xr - qf * kPi2Hi) - qf * kPi2Lo;
    float r2 = r * r;
    float s = ((-1.9515295891e-4f * r2 + 8.3321608736e-3f) * r2 - 1.6666654611e-1f) * r2 * r + r;
    float c = ((2.443315711809948e-5f * r2 - 1.388731625493765e-3f) * r2 + 4.166664568298827e-2f) * r2 * r2 - 0.5f * r2 + 1.0f;
    int32_t quad = q & 3;
    float sv = (quad & 1) ? c : s;
    float cv = (quad & 1) ? -s : c;
    if (quad & 2) { sv = -sv; cv = -cv; }
    s_out = sv;
    c_out = cv;
}

#if defined(__AVX2__) && defined(__FMA__)
inline __m256 avx2_exp_neg_ps(__m256 x) {
    const __m256 v_min = _mm256_set1_ps(-87.0f);
    const __m256 live = _mm256_cmp_ps(x, v_min, _CMP_GT_OQ);
    const __m256 xc = _mm256_max_ps(x, v_min);
    const __m256 kf = _mm256_round_ps(
        _mm256_mul_ps(xc, _mm256_set1_ps(1.4426950408889634f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256 r = _mm256_fnmadd_ps(kf, _mm256_set1_ps(0.693359375f), xc);
    r = _mm256_fnmadd_ps(kf, _mm256_set1_ps(-2.12194440e-4f), r);
    __m256 y = _mm256_set1_ps(1.9875691500e-4f);
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.3981999507e-3f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(8.3334519073e-3f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(4.1665795894e-2f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.6666665459e-1f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(5.0000001201e-1f));
    const __m256 r2 = _mm256_mul_ps(r, r);
    y = _mm256_fmadd_ps(y, r2, _mm256_add_ps(r, _mm256_set1_ps(1.0f)));
    const __m256i ki = _mm256_cvtps_epi32(kf);
    const __m256 p2 = _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_add_epi32(ki, _mm256_set1_epi32(127)), 23));
    return _mm256_and_ps(_mm256_mul_ps(y, p2), live);
}

inline void avx2_sincos_ps(__m256 x, __m256& s_out, __m256& c_out) {
    const __m256 n2pi = _mm256_round_ps(
        _mm256_mul_ps(x, _mm256_set1_ps(0.15915494309189535f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256 xr = _mm256_fnmadd_ps(n2pi, _mm256_set1_ps(6.28125f), x);
    xr = _mm256_fnmadd_ps(n2pi, _mm256_set1_ps(1.9353071795864769e-3f), xr);
    xr = _mm256_fnmadd_ps(n2pi, _mm256_set1_ps(2.6606498924212979e-7f), xr);

    const __m256 qf = _mm256_round_ps(
        _mm256_mul_ps(xr, _mm256_set1_ps(0.6366197723675814f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256 r = _mm256_fnmadd_ps(qf, _mm256_set1_ps(1.5703125f), xr);
    r = _mm256_fnmadd_ps(qf, _mm256_set1_ps(4.83826794897e-4f), r);
    const __m256 r2 = _mm256_mul_ps(r, r);

    __m256 sp = _mm256_set1_ps(-1.9515295891e-4f);
    sp = _mm256_fmadd_ps(sp, r2, _mm256_set1_ps(8.3321608736e-3f));
    sp = _mm256_fmadd_ps(sp, r2, _mm256_set1_ps(-1.6666654611e-1f));
    const __m256 s = _mm256_fmadd_ps(sp, _mm256_mul_ps(r2, r), r);

    __m256 cp = _mm256_set1_ps(2.443315711809948e-5f);
    cp = _mm256_fmadd_ps(cp, r2, _mm256_set1_ps(-1.388731625493765e-3f));
    cp = _mm256_fmadd_ps(cp, r2, _mm256_set1_ps(4.166664568298827e-2f));
    const __m256 c = _mm256_fmadd_ps(cp, _mm256_mul_ps(r2, r2),
                                     _mm256_fnmadd_ps(_mm256_set1_ps(0.5f), r2, _mm256_set1_ps(1.0f)));

    const __m256i qi = _mm256_cvtps_epi32(qf);
    const __m256 swap_mask = _mm256_castsi256_ps(_mm256_slli_epi32(qi, 31));
    const __m256 sign_mask = _mm256_set1_ps(-0.0f);
    const __m256 neg_q2 = _mm256_and_ps(_mm256_castsi256_ps(_mm256_slli_epi32(qi, 30)), sign_mask);
    const __m256 neg_q1 = _mm256_and_ps(swap_mask, sign_mask);

    const __m256 sv = _mm256_blendv_ps(s, c, swap_mask);
    const __m256 cv = _mm256_xor_ps(_mm256_blendv_ps(c, s, swap_mask), neg_q1);
    s_out = _mm256_xor_ps(sv, neg_q2);
    c_out = _mm256_xor_ps(cv, neg_q2);
}
#endif

#if defined(__AVX512F__) && defined(__AVX512DQ__)
inline __m512 avx512_exp_neg_ps(__m512 x) {
    const __m512 v_min = _mm512_set1_ps(-87.0f);
    const __mmask16 live = _mm512_cmp_ps_mask(x, v_min, _CMP_GT_OQ);
    const __m512 xc = _mm512_max_ps(x, v_min);
    const __m512 kf = _mm512_roundscale_ps(
        _mm512_mul_ps(xc, _mm512_set1_ps(1.4426950408889634f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512 r = _mm512_fnmadd_ps(kf, _mm512_set1_ps(0.693359375f), xc);
    r = _mm512_fnmadd_ps(kf, _mm512_set1_ps(-2.12194440e-4f), r);
    __m512 y = _mm512_set1_ps(1.9875691500e-4f);
    y = _mm512_fmadd_ps(y, r, _mm512_set1_ps(1.3981999507e-3f));
    y = _mm512_fmadd_ps(y, r, _mm512_set1_ps(8.3334519073e-3f));
    y = _mm512_fmadd_ps(y, r, _mm512_set1_ps(4.1665795894e-2f));
    y = _mm512_fmadd_ps(y, r, _mm512_set1_ps(1.6666665459e-1f));
    y = _mm512_fmadd_ps(y, r, _mm512_set1_ps(5.0000001201e-1f));
    const __m512 r2 = _mm512_mul_ps(r, r);
    y = _mm512_fmadd_ps(y, r2, _mm512_add_ps(r, _mm512_set1_ps(1.0f)));
    const __m512i ki = _mm512_cvtps_epi32(kf);
    const __m512 p2 = _mm512_castsi512_ps(_mm512_slli_epi32(_mm512_add_epi32(ki, _mm512_set1_epi32(127)), 23));
    return _mm512_maskz_mul_ps(live, y, p2);
}

inline void avx512_sincos_ps(__m512 x, __m512& s_out, __m512& c_out) {
    const __m512 n2pi = _mm512_roundscale_ps(
        _mm512_mul_ps(x, _mm512_set1_ps(0.15915494309189535f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512 xr = _mm512_fnmadd_ps(n2pi, _mm512_set1_ps(6.28125f), x);
    xr = _mm512_fnmadd_ps(n2pi, _mm512_set1_ps(1.9353071795864769e-3f), xr);
    xr = _mm512_fnmadd_ps(n2pi, _mm512_set1_ps(2.6606498924212979e-7f), xr);

    const __m512 qf = _mm512_roundscale_ps(
        _mm512_mul_ps(xr, _mm512_set1_ps(0.6366197723675814f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512 r = _mm512_fnmadd_ps(qf, _mm512_set1_ps(1.5703125f), xr);
    r = _mm512_fnmadd_ps(qf, _mm512_set1_ps(4.83826794897e-4f), r);
    const __m512 r2 = _mm512_mul_ps(r, r);

    __m512 sp = _mm512_set1_ps(-1.9515295891e-4f);
    sp = _mm512_fmadd_ps(sp, r2, _mm512_set1_ps(8.3321608736e-3f));
    sp = _mm512_fmadd_ps(sp, r2, _mm512_set1_ps(-1.6666654611e-1f));
    const __m512 s = _mm512_fmadd_ps(sp, _mm512_mul_ps(r2, r), r);

    __m512 cp = _mm512_set1_ps(2.443315711809948e-5f);
    cp = _mm512_fmadd_ps(cp, r2, _mm512_set1_ps(-1.388731625493765e-3f));
    cp = _mm512_fmadd_ps(cp, r2, _mm512_set1_ps(4.166664568298827e-2f));
    const __m512 c = _mm512_fmadd_ps(cp, _mm512_mul_ps(r2, r2),
                                     _mm512_fnmadd_ps(_mm512_set1_ps(0.5f), r2, _mm512_set1_ps(1.0f)));

    const __m512i qi = _mm512_cvtps_epi32(qf);
    const __mmask16 m_bit0 = _mm512_test_epi32_mask(qi, _mm512_set1_epi32(1));
    const __mmask16 m_bit1 = _mm512_test_epi32_mask(qi, _mm512_set1_epi32(2));
    const __m512 sign_mask = _mm512_set1_ps(-0.0f);

    const __m512 sv = _mm512_mask_blend_ps(m_bit0, s, c);
    const __m512 cv = _mm512_mask_blend_ps(m_bit0, c, _mm512_xor_ps(s, sign_mask));
    s_out = _mm512_mask_xor_ps(sv, m_bit1, sv, sign_mask);
    c_out = _mm512_mask_xor_ps(cv, m_bit1, cv, sign_mask);
}
#endif

// Fast 2-pass Pivoted Real Cholesky-QR2 (4 total OMP regions, O(1) barriers!):
// Input A_cols [r x N] (col-major); Output Q_rows [N x k_out] (row-major, stride = k_out).
void real_cholqr2(int32_t N, int32_t r, const std::vector<double>& A_cols,
                  std::vector<double>& Q_rows, int32_t& k_out, double rel_drop = 1e-11) {
    k_out = 0;
    if (r <= 0 || N <= 0) return;

    // Step 1: Gram matrix G = A^T A [r x r] in ONE parallel region (contiguous AVX2 dots!)
    std::vector<double> G(static_cast<size_t>(r) * r, 0.0);
    #pragma omp parallel for schedule(dynamic, 1)
    for (int32_t a = 0; a < r; ++a) {
        const double* ca = A_cols.data() + static_cast<size_t>(a) * N;
        for (int32_t b = a; b < r; ++b) {
            const double* cb = A_cols.data() + static_cast<size_t>(b) * N;
            double s = 0.0;
            for (int32_t i = 0; i < N; ++i) s += ca[i] * cb[i];
            G[static_cast<size_t>(a) * r + b] = s;
            G[static_cast<size_t>(b) * r + a] = s;
        }
    }

    // Step 2: Single-threaded Pivoted Cholesky G_perm = L L^T (ZERO barriers!)
    std::vector<int32_t> perm(r);
    std::iota(perm.begin(), perm.end(), 0);
    std::vector<double> diag(r);
    double max_d = 0.0;
    for (int32_t a = 0; a < r; ++a) {
        diag[a] = G[static_cast<size_t>(a) * r + a];
        if (diag[a] > max_d) max_d = diag[a];
    }
    if (max_d <= 1e-30) return;
    const double d_thr = rel_drop * max_d;

    std::vector<double> L(static_cast<size_t>(r) * r, 0.0);
    int32_t k = 0;
    for (int32_t j = 0; j < r; ++j) {
        int32_t piv = j;
        double best = diag[j];
        for (int32_t c = j + 1; c < r; ++c) {
            if (diag[c] > best) { best = diag[c]; piv = c; }
        }
        if (best <= d_thr) break;
        if (piv != j) {
            std::swap(perm[j], perm[piv]);
            std::swap(diag[j], diag[piv]);
            for (int32_t c = 0; c < r; ++c) std::swap(G[static_cast<size_t>(j) * r + c], G[static_cast<size_t>(piv) * r + c]);
            for (int32_t row = 0; row < r; ++row) std::swap(G[static_cast<size_t>(row) * r + j], G[static_cast<size_t>(row) * r + piv]);
            for (int32_t c = 0; c < j; ++c) std::swap(L[static_cast<size_t>(j) * r + c], L[static_cast<size_t>(piv) * r + c]);
        }
        const double ljj = std::sqrt(best);
        L[static_cast<size_t>(j) * r + j] = ljj;
        const double inv_ljj = 1.0 / ljj;
        for (int32_t i = j + 1; i < r; ++i) {
            double s = G[static_cast<size_t>(i) * r + j];
            for (int32_t t = 0; t < j; ++t) s -= L[static_cast<size_t>(i) * r + t] * L[static_cast<size_t>(j) * r + t];
            double lij = s * inv_ljj;
            L[static_cast<size_t>(i) * r + j] = lij;
            diag[i] = std::max(0.0, diag[i] - lij * lij);
        }
        ++k;
    }
    if (k <= 0) return;

    // Invert k x k lower-triangular L -> Linv
    std::vector<double> Linv(static_cast<size_t>(k) * k, 0.0);
    for (int32_t c = 0; c < k; ++c) {
        Linv[static_cast<size_t>(c) * k + c] = 1.0 / L[static_cast<size_t>(c) * r + c];
        for (int32_t i = c + 1; i < k; ++i) {
            double s = 0.0;
            for (int32_t t = c; t < i; ++t) s -= L[static_cast<size_t>(i) * r + t] * Linv[static_cast<size_t>(t) * k + c];
            Linv[static_cast<size_t>(i) * k + c] = s / L[static_cast<size_t>(i) * r + i];
        }
    }

    // Pass 1: Q1 = A_perm * L^{-T} [k x N] (col-major)
    std::vector<double> Q1(static_cast<size_t>(k) * N, 0.0);
    #pragma omp parallel for schedule(static)
    for (int32_t c = 0; c < k; ++c) {
        double* qc = Q1.data() + static_cast<size_t>(c) * N;
        const double* linv_row = Linv.data() + static_cast<size_t>(c) * k;
        for (int32_t p = 0; p <= c; ++p) {
            const double coef = linv_row[p];
            const double* ap = A_cols.data() + static_cast<size_t>(perm[p]) * N;
            for (int32_t i = 0; i < N; ++i) qc[i] += coef * ap[i];
        }
    }

    // Pass 2: G2 = Q1^T Q1 -> Cholesky L2 -> Q_rows = (Q1 * L2^{-T})^T [N x k]
    std::vector<double> G2(static_cast<size_t>(k) * k, 0.0);
    #pragma omp parallel for schedule(dynamic, 1)
    for (int32_t a = 0; a < k; ++a) {
        const double* qa = Q1.data() + static_cast<size_t>(a) * N;
        for (int32_t b = a; b < k; ++b) {
            const double* qb = Q1.data() + static_cast<size_t>(b) * N;
            double s = 0.0;
            for (int32_t i = 0; i < N; ++i) s += qa[i] * qb[i];
            G2[static_cast<size_t>(a) * k + b] = s;
            G2[static_cast<size_t>(b) * k + a] = s;
        }
    }
    std::vector<double> L2(static_cast<size_t>(k) * k, 0.0), L2inv(static_cast<size_t>(k) * k, 0.0);
    bool pass2_ok = true;
    for (int32_t j = 0; j < k; ++j) {
        double s = G2[static_cast<size_t>(j) * k + j];
        for (int32_t t = 0; t < j; ++t) s -= L2[static_cast<size_t>(j) * k + t] * L2[static_cast<size_t>(j) * k + t];
        if (s <= 1e-12) { pass2_ok = false; break; }
        double ljj = std::sqrt(s);
        L2[static_cast<size_t>(j) * k + j] = ljj;
        double inv = 1.0 / ljj;
        for (int32_t i = j + 1; i < k; ++i) {
            double v = G2[static_cast<size_t>(i) * k + j];
            for (int32_t t = 0; t < j; ++t) v -= L2[static_cast<size_t>(i) * k + t] * L2[static_cast<size_t>(j) * k + t];
            L2[static_cast<size_t>(i) * k + j] = v * inv;
        }
    }
    if (pass2_ok) {
        for (int32_t c = 0; c < k; ++c) {
            L2inv[static_cast<size_t>(c) * k + c] = 1.0 / L2[static_cast<size_t>(c) * k + c];
            for (int32_t i = c + 1; i < k; ++i) {
                double s = 0.0;
                for (int32_t t = c; t < i; ++t) s -= L2[static_cast<size_t>(i) * k + t] * L2inv[static_cast<size_t>(t) * k + c];
                L2inv[static_cast<size_t>(i) * k + c] = s / L2[static_cast<size_t>(i) * k + i];
            }
        }
    } else {
        for (int32_t c = 0; c < k; ++c) L2inv[static_cast<size_t>(c) * k + c] = 1.0;
    }

    Q_rows.assign(static_cast<size_t>(N) * k, 0.0);
    #pragma omp parallel for schedule(static)
    for (int32_t i0 = 0; i0 < N; i0 += 64) {
        const int32_t i1 = std::min(i0 + 64, N);
        const int32_t bl = i1 - i0;
        alignas(32) double buf[64];
        for (int32_t c = 0; c < k; ++c) {
            std::fill(buf, buf + bl, 0.0);
            const double* lr = L2inv.data() + static_cast<size_t>(c) * k;
            for (int32_t p = 0; p <= c; ++p) {
                const double coef = lr[p];
                const double* qp = Q1.data() + static_cast<size_t>(p) * N + i0;
                for (int32_t b = 0; b < bl; ++b) buf[b] += coef * qp[b];
            }
            for (int32_t b = 0; b < bl; ++b) Q_rows[static_cast<size_t>(i0 + b) * k + c] = buf[b];
        }
    }
    k_out = k;
}

// Single-threaded cache-contiguous column-pivoted real Householder RRQR pseudoinverse: M = A^+ [k x s]
bool real_rrqr_pinv(int32_t s, int32_t k, const std::vector<double>& A_in,
                    std::vector<double>& M_out, double rel_tol = 1e-11) {
    if (k <= 0 || s < k) return false;
    std::vector<double> R_cm(static_cast<size_t>(k) * s);
    for (int32_t r = 0; r < s; ++r)
        for (int32_t c = 0; c < k; ++c)
            R_cm[static_cast<size_t>(c) * s + r] = A_in[static_cast<size_t>(r) * k + c];

    std::vector<double> Qt_cm(static_cast<size_t>(s) * s, 0.0);
    for (int32_t i = 0; i < s; ++i) Qt_cm[static_cast<size_t>(i) * s + i] = 1.0;

    std::vector<int32_t> perm(k);
    std::iota(perm.begin(), perm.end(), 0);
    std::vector<double> col_n2(k, 0.0);
    for (int32_t c = 0; c < k; ++c) {
        double sn = 0.0;
        const double* col = R_cm.data() + static_cast<size_t>(c) * s;
        for (int32_t r = 0; r < s; ++r) sn += col[r] * col[r];
        col_n2[c] = sn;
    }

    std::vector<double> u(s);
    for (int32_t j = 0; j < k; ++j) {
        int32_t piv = j;
        double best = col_n2[j];
        for (int32_t c = j + 1; c < k; ++c) {
            if (col_n2[c] > best) { best = col_n2[c]; piv = c; }
        }
        if (piv != j) {
            std::swap(perm[j], perm[piv]);
            std::swap(col_n2[j], col_n2[piv]);
            double* cj = R_cm.data() + static_cast<size_t>(j) * s;
            double* cp = R_cm.data() + static_cast<size_t>(piv) * s;
            for (int32_t r = 0; r < s; ++r) std::swap(cj[r], cp[r]);
        }
        double* cj = R_cm.data() + static_cast<size_t>(j) * s;
        double nx2 = 0.0;
        for (int32_t r = j; r < s; ++r) nx2 += cj[r] * cj[r];
        double nx = std::sqrt(nx2);
        if (nx <= 1e-15) continue;
        double x0 = cj[j];
        double alpha = (x0 >= 0.0) ? nx : -nx;
        u[j] = x0 + alpha;
        double un2 = u[j] * u[j];
        for (int32_t r = j + 1; r < s; ++r) { u[r] = cj[r]; un2 += u[r] * u[r]; }
        double beta = 2.0 / un2;
        cj[j] = -alpha;
        for (int32_t r = j + 1; r < s; ++r) cj[r] = 0.0;

        for (int32_t c = j + 1; c < k; ++c) {
            double* cc = R_cm.data() + static_cast<size_t>(c) * s;
            double dot = 0.0;
            for (int32_t r = j; r < s; ++r) dot += u[r] * cc[r];
            double sc = beta * dot;
            double rem = 0.0;
            for (int32_t r = j; r < s; ++r) {
                double nv = cc[r] - sc * u[r];
                cc[r] = nv;
                if (r > j) rem += nv * nv;
            }
            col_n2[c] = rem;
        }
        for (int32_t c = 0; c < s; ++c) {
            double* qc = Qt_cm.data() + static_cast<size_t>(c) * s;
            double dot = 0.0;
            for (int32_t r = j; r < s; ++r) dot += u[r] * qc[r];
            double sc = beta * dot;
            for (int32_t r = j; r < s; ++r) qc[r] -= sc * u[r];
        }
    }

    double r00 = std::abs(R_cm[0]);
    if (r00 <= 1e-15) return false;
    int32_t rank_eff = 0;
    while (rank_eff < k && std::abs(R_cm[static_cast<size_t>(rank_eff) * s + rank_eff]) > rel_tol * r00) {
        ++rank_eff;
    }
    if (rank_eff == 0) return false;

    std::vector<double> Mp(static_cast<size_t>(k) * s, 0.0);
    for (int32_t col = 0; col < s; ++col) {
        const double* qc = Qt_cm.data() + static_cast<size_t>(col) * s;
        for (int32_t i = rank_eff - 1; i >= 0; --i) {
            double sum = qc[i];
            for (int32_t c = i + 1; c < rank_eff; ++c) {
                sum -= R_cm[static_cast<size_t>(c) * s + i] * Mp[static_cast<size_t>(c) * s + col];
            }
            Mp[static_cast<size_t>(i) * s + col] = sum / R_cm[static_cast<size_t>(i) * s + i];
        }
    }
    M_out.assign(static_cast<size_t>(k) * s, 0.0);
    for (int32_t i = 0; i < k; ++i) {
        std::memcpy(M_out.data() + static_cast<size_t>(perm[i]) * s,
                    Mp.data() + static_cast<size_t>(i) * s,
                    static_cast<size_t>(s) * sizeof(double));
    }
    return true;
}

// Fast 2-pass Pivoted Complex Hermitian Cholesky-QR2 (4 total OMP regions, O(1) barriers!):
// Input SoA A_re, A_im [r x N] (col-major);
// Outputs FP32 row-major Q_re_f32, Q_im_f32 [N x k_out] AND FP64 Q_J [s x k_out] at row_lm!
void complex_cholqr2(int32_t N, int32_t r,
                     const std::vector<double>& A_re, const std::vector<double>& A_im,
                     const std::vector<int32_t>& row_lm,
                     std::vector<float>& Q_re_f32, std::vector<float>& Q_im_f32,
                     std::vector<Cpx>& Q_J_out, int32_t& k_out, double rel_drop = 1e-11) {
    k_out = 0;
    if (r <= 0 || N <= 0) return;

    // Step 1: Hermitian Gram G = A^H A [r x r] in ONE parallel region (100% SoA AVX2 dots!)
    std::vector<Cpx> G(static_cast<size_t>(r) * r, {0.0, 0.0});
    #pragma omp parallel for schedule(dynamic, 1)
    for (int32_t a = 0; a < r; ++a) {
        const double* ar = A_re.data() + static_cast<size_t>(a) * N;
        const double* ai = A_im.data() + static_cast<size_t>(a) * N;
        for (int32_t b = a; b < r; ++b) {
            const double* br = A_re.data() + static_cast<size_t>(b) * N;
            const double* bi = A_im.data() + static_cast<size_t>(b) * N;
            double sr = 0.0, si = 0.0;
            for (int32_t i = 0; i < N; ++i) {
                sr += ar[i] * br[i] + ai[i] * bi[i];
                si += ar[i] * bi[i] - ai[i] * br[i];
            }
            if (a == b) {
                G[static_cast<size_t>(a) * r + a] = {sr, 0.0};
            } else {
                G[static_cast<size_t>(a) * r + b] = {sr, si};
                G[static_cast<size_t>(b) * r + a] = {sr, -si};
            }
        }
    }

    // Step 2: Single-threaded Pivoted Hermitian Cholesky G_perm = L L^H
    std::vector<int32_t> perm(r);
    std::iota(perm.begin(), perm.end(), 0);
    std::vector<double> diag(r);
    double max_d = 0.0;
    for (int32_t a = 0; a < r; ++a) {
        diag[a] = G[static_cast<size_t>(a) * r + a].re;
        if (diag[a] > max_d) max_d = diag[a];
    }
    if (max_d <= 1e-30) return;
    const double d_thr = rel_drop * max_d;

    std::vector<Cpx> L(static_cast<size_t>(r) * r, {0.0, 0.0});
    int32_t k = 0;
    for (int32_t j = 0; j < r; ++j) {
        int32_t piv = j;
        double best = diag[j];
        for (int32_t c = j + 1; c < r; ++c) {
            if (diag[c] > best) { best = diag[c]; piv = c; }
        }
        if (best <= d_thr) break;
        if (piv != j) {
            std::swap(perm[j], perm[piv]);
            std::swap(diag[j], diag[piv]);
            for (int32_t c = 0; c < r; ++c) std::swap(G[static_cast<size_t>(j) * r + c], G[static_cast<size_t>(piv) * r + c]);
            for (int32_t row = 0; row < r; ++row) std::swap(G[static_cast<size_t>(row) * r + j], G[static_cast<size_t>(row) * r + piv]);
            for (int32_t c = 0; c < j; ++c) std::swap(L[static_cast<size_t>(j) * r + c], L[static_cast<size_t>(piv) * r + c]);
        }
        const double ljj = std::sqrt(best);
        L[static_cast<size_t>(j) * r + j] = {ljj, 0.0};
        const double inv_ljj = 1.0 / ljj;
        for (int32_t i = j + 1; i < r; ++i) {
            Cpx s = G[static_cast<size_t>(i) * r + j];
            for (int32_t t = 0; t < j; ++t) {
                const Cpx& lit = L[static_cast<size_t>(i) * r + t];
                const Cpx& ljt = L[static_cast<size_t>(j) * r + t];
                // lit * conj(ljt)
                s.re -= lit.re * ljt.re + lit.im * ljt.im;
                s.im -= lit.im * ljt.re - lit.re * ljt.im;
            }
            Cpx lij = {s.re * inv_ljj, s.im * inv_ljj};
            L[static_cast<size_t>(i) * r + j] = lij;
            diag[i] = std::max(0.0, diag[i] - lij.norm2());
        }
        ++k;
    }
    if (k <= 0) return;

    // Invert k x k lower-triangular L -> Linv
    std::vector<Cpx> Linv(static_cast<size_t>(k) * k, {0.0, 0.0});
    for (int32_t c = 0; c < k; ++c) {
        Linv[static_cast<size_t>(c) * k + c] = {1.0 / L[static_cast<size_t>(c) * r + c].re, 0.0};
        for (int32_t i = c + 1; i < k; ++i) {
            Cpx s{0.0, 0.0};
            for (int32_t t = c; t < i; ++t) s -= L[static_cast<size_t>(i) * r + t] * Linv[static_cast<size_t>(t) * k + c];
            const double inv_ii = 1.0 / L[static_cast<size_t>(i) * r + i].re;
            Linv[static_cast<size_t>(i) * k + c] = {s.re * inv_ii, s.im * inv_ii};
        }
    }

    // Pass 1: Q1 = A_perm * L^{-H} (SoA [k x N])
    std::vector<double> Q1_re(static_cast<size_t>(k) * N, 0.0);
    std::vector<double> Q1_im(static_cast<size_t>(k) * N, 0.0);
    #pragma omp parallel for schedule(static)
    for (int32_t c = 0; c < k; ++c) {
        double* qcr = Q1_re.data() + static_cast<size_t>(c) * N;
        double* qci = Q1_im.data() + static_cast<size_t>(c) * N;
        const Cpx* lr = Linv.data() + static_cast<size_t>(c) * k;
        for (int32_t p = 0; p <= c; ++p) {
            // coef = conj(Linv[c, p])
            const double cr = lr[p].re, ci = -lr[p].im;
            const double* apr = A_re.data() + static_cast<size_t>(perm[p]) * N;
            const double* api = A_im.data() + static_cast<size_t>(perm[p]) * N;
            for (int32_t i = 0; i < N; ++i) {
                qcr[i] += apr[i] * cr - api[i] * ci;
                qci[i] += apr[i] * ci + api[i] * cr;
            }
        }
    }

    // Pass 2: G2 = Q1^H Q1 -> Cholesky L2 -> L2inv -> directly emit FP32 Q [N x k] & FP64 Q_J [s x k]!
    std::vector<Cpx> G2(static_cast<size_t>(k) * k, {0.0, 0.0});
    #pragma omp parallel for schedule(dynamic, 1)
    for (int32_t a = 0; a < k; ++a) {
        const double* ar = Q1_re.data() + static_cast<size_t>(a) * N;
        const double* ai = Q1_im.data() + static_cast<size_t>(a) * N;
        for (int32_t b = a; b < k; ++b) {
            const double* br = Q1_re.data() + static_cast<size_t>(b) * N;
            const double* bi = Q1_im.data() + static_cast<size_t>(b) * N;
            double sr = 0.0, si = 0.0;
            for (int32_t i = 0; i < N; ++i) {
                sr += ar[i] * br[i] + ai[i] * bi[i];
                si += ar[i] * bi[i] - ai[i] * br[i];
            }
            if (a == b) { G2[static_cast<size_t>(a) * k + a] = {sr, 0.0}; }
            else {
                G2[static_cast<size_t>(a) * k + b] = {sr, si};
                G2[static_cast<size_t>(b) * k + a] = {sr, -si};
            }
        }
    }

    std::vector<Cpx> L2(static_cast<size_t>(k) * k, {0.0, 0.0}), L2inv(static_cast<size_t>(k) * k, {0.0, 0.0});
    bool pass2_ok = true;
    for (int32_t j = 0; j < k; ++j) {
        double s = G2[static_cast<size_t>(j) * k + j].re;
        for (int32_t t = 0; t < j; ++t) s -= L2[static_cast<size_t>(j) * k + t].norm2();
        if (s <= 1e-12) { pass2_ok = false; break; }
        double ljj = std::sqrt(s);
        L2[static_cast<size_t>(j) * k + j] = {ljj, 0.0};
        double inv = 1.0 / ljj;
        for (int32_t i = j + 1; i < k; ++i) {
            Cpx v = G2[static_cast<size_t>(i) * k + j];
            for (int32_t t = 0; t < j; ++t) {
                const Cpx& lit = L2[static_cast<size_t>(i) * k + t];
                const Cpx& ljt = L2[static_cast<size_t>(j) * k + t];
                v.re -= lit.re * ljt.re + lit.im * ljt.im;
                v.im -= lit.im * ljt.re - lit.re * ljt.im;
            }
            L2[static_cast<size_t>(i) * k + j] = {v.re * inv, v.im * inv};
        }
    }
    if (pass2_ok) {
        for (int32_t c = 0; c < k; ++c) {
            L2inv[static_cast<size_t>(c) * k + c] = {1.0 / L2[static_cast<size_t>(c) * k + c].re, 0.0};
            for (int32_t i = c + 1; i < k; ++i) {
                Cpx s{0.0, 0.0};
                for (int32_t t = c; t < i; ++t) s -= L2[static_cast<size_t>(i) * k + t] * L2inv[static_cast<size_t>(t) * k + c];
                const double inv_ii = 1.0 / L2[static_cast<size_t>(i) * k + i].re;
                L2inv[static_cast<size_t>(i) * k + c] = {s.re * inv_ii, s.im * inv_ii};
            }
        }
    } else {
        for (int32_t c = 0; c < k; ++c) L2inv[static_cast<size_t>(c) * k + c] = {1.0, 0.0};
    }

    Q_re_f32.resize(static_cast<size_t>(N) * k);
    Q_im_f32.resize(static_cast<size_t>(N) * k);
    #pragma omp parallel for schedule(static)
    for (int32_t i0 = 0; i0 < N; i0 += 64) {
        const int32_t i1 = std::min(i0 + 64, N);
        const int32_t bl = i1 - i0;
        alignas(32) double br[64], bi[64];
        for (int32_t c = 0; c < k; ++c) {
            std::fill(br, br + bl, 0.0);
            std::fill(bi, bi + bl, 0.0);
            const Cpx* lr = L2inv.data() + static_cast<size_t>(c) * k;
            for (int32_t p = 0; p <= c; ++p) {
                const double cr = lr[p].re, ci = -lr[p].im;
                const double* qpr = Q1_re.data() + static_cast<size_t>(p) * N + i0;
                const double* qpi = Q1_im.data() + static_cast<size_t>(p) * N + i0;
                for (int32_t b = 0; b < bl; ++b) {
                    br[b] += qpr[b] * cr - qpi[b] * ci;
                    bi[b] += qpr[b] * ci + qpi[b] * cr;
                }
            }
            for (int32_t b = 0; b < bl; ++b) {
                Q_re_f32[static_cast<size_t>(i0 + b) * k + c] = static_cast<float>(br[b]);
                Q_im_f32[static_cast<size_t>(i0 + b) * k + c] = static_cast<float>(bi[b]);
            }
        }
    }

    // Exact FP64 Q_J at row_lm
    const int32_t s = static_cast<int32_t>(row_lm.size());
    Q_J_out.resize(static_cast<size_t>(s) * k);
    for (int32_t a = 0; a < s; ++a) {
        const int32_t ia = row_lm[a];
        for (int32_t c = 0; c < k; ++c) {
            const Cpx* lr = L2inv.data() + static_cast<size_t>(c) * k;
            double sr = 0.0, si = 0.0;
            for (int32_t p = 0; p <= c; ++p) {
                const double cr = lr[p].re, ci = -lr[p].im;
                const double qr = Q1_re[static_cast<size_t>(p) * N + ia];
                const double qi = Q1_im[static_cast<size_t>(p) * N + ia];
                sr += qr * cr - qi * ci;
                si += qr * ci + qi * cr;
            }
            Q_J_out[static_cast<size_t>(a) * k + c] = {sr, si};
        }
    }
    k_out = k;
}

// Single-threaded cache-contiguous column-pivoted complex Householder RRQR pseudoinverse: M = A^+ [k x s]
bool complex_rrqr_pinv(int32_t s, int32_t k, const std::vector<Cpx>& A_in,
                       std::vector<Cpx>& M_out, double rel_tol = 1e-10) {
    if (k <= 0 || s < k) return false;
    std::vector<Cpx> R_cm(static_cast<size_t>(k) * s);
    for (int32_t r = 0; r < s; ++r)
        for (int32_t c = 0; c < k; ++c)
            R_cm[static_cast<size_t>(c) * s + r] = A_in[static_cast<size_t>(r) * k + c];

    std::vector<Cpx> Qt_cm(static_cast<size_t>(s) * s, {0.0, 0.0});
    for (int32_t i = 0; i < s; ++i) Qt_cm[static_cast<size_t>(i) * s + i] = {1.0, 0.0};

    std::vector<int32_t> perm(k);
    std::iota(perm.begin(), perm.end(), 0);
    std::vector<double> col_n2(k, 0.0);
    for (int32_t c = 0; c < k; ++c) {
        double sn = 0.0;
        const Cpx* col = R_cm.data() + static_cast<size_t>(c) * s;
        for (int32_t r = 0; r < s; ++r) sn += col[r].norm2();
        col_n2[c] = sn;
    }

    std::vector<Cpx> u(s);
    for (int32_t j = 0; j < k; ++j) {
        int32_t piv = j;
        double best = col_n2[j];
        for (int32_t c = j + 1; c < k; ++c) {
            if (col_n2[c] > best) { best = col_n2[c]; piv = c; }
        }
        if (piv != j) {
            std::swap(perm[j], perm[piv]);
            std::swap(col_n2[j], col_n2[piv]);
            Cpx* cj = R_cm.data() + static_cast<size_t>(j) * s;
            Cpx* cp = R_cm.data() + static_cast<size_t>(piv) * s;
            for (int32_t r = 0; r < s; ++r) std::swap(cj[r], cp[r]);
        }
        Cpx* cj = R_cm.data() + static_cast<size_t>(j) * s;
        double nx2 = 0.0;
        for (int32_t r = j; r < s; ++r) nx2 += cj[r].norm2();
        double nx = std::sqrt(nx2);
        if (nx <= 1e-15) continue;
        Cpx x0 = cj[j];
        double ax0 = x0.abs();
        Cpx ph = (ax0 > 0.0) ? Cpx{x0.re / ax0, x0.im / ax0} : Cpx{1.0, 0.0};
        Cpx alpha = ph * nx;
        u[j] = x0 + alpha;
        double un2 = u[j].norm2();
        for (int32_t r = j + 1; r < s; ++r) { u[r] = cj[r]; un2 += u[r].norm2(); }
        double beta = 2.0 / un2;
        cj[j] = -alpha;
        for (int32_t r = j + 1; r < s; ++r) cj[r] = {0.0, 0.0};

        for (int32_t c = j + 1; c < k; ++c) {
            Cpx* cc = R_cm.data() + static_cast<size_t>(c) * s;
            Cpx dot{0.0, 0.0};
            for (int32_t r = j; r < s; ++r) {
                dot.re += u[r].re * cc[r].re + u[r].im * cc[r].im;
                dot.im += u[r].re * cc[r].im - u[r].im * cc[r].re;
            }
            Cpx sc = dot * beta;
            double rem = 0.0;
            for (int32_t r = j; r < s; ++r) {
                Cpx nv = cc[r] - u[r] * sc;
                cc[r] = nv;
                if (r > j) rem += nv.norm2();
            }
            col_n2[c] = rem;
        }
        for (int32_t c = 0; c < s; ++c) {
            Cpx* qc = Qt_cm.data() + static_cast<size_t>(c) * s;
            Cpx dot{0.0, 0.0};
            for (int32_t r = j; r < s; ++r) {
                dot.re += u[r].re * qc[r].re + u[r].im * qc[r].im;
                dot.im += u[r].re * qc[r].im - u[r].im * qc[r].re;
            }
            Cpx sc = dot * beta;
            for (int32_t r = j; r < s; ++r) qc[r] -= u[r] * sc;
        }
    }

    double r00 = R_cm[0].abs();
    if (r00 <= 1e-15) return false;
    int32_t rank_eff = 0;
    while (rank_eff < k && R_cm[static_cast<size_t>(rank_eff) * s + rank_eff].abs() > rel_tol * r00) {
        ++rank_eff;
    }
    if (rank_eff == 0) return false;

    std::vector<Cpx> Mp(static_cast<size_t>(k) * s, {0.0, 0.0});
    for (int32_t col = 0; col < s; ++col) {
        const Cpx* qc = Qt_cm.data() + static_cast<size_t>(col) * s;
        for (int32_t i = rank_eff - 1; i >= 0; --i) {
            Cpx sum = qc[i];
            for (int32_t c = i + 1; c < rank_eff; ++c) {
                sum -= R_cm[static_cast<size_t>(c) * s + i] * Mp[static_cast<size_t>(c) * s + col];
            }
            Mp[static_cast<size_t>(i) * s + col] = cpx_div(sum, R_cm[static_cast<size_t>(i) * s + i]);
        }
    }
    M_out.assign(static_cast<size_t>(k) * s, {0.0, 0.0});
    for (int32_t i = 0; i < k; ++i) {
        std::memcpy(M_out.data() + static_cast<size_t>(perm[i]) * s,
                    Mp.data() + static_cast<size_t>(i) * s,
                    static_cast<size_t>(s) * sizeof(Cpx));
    }
    return true;
}

class RefStrongSolver final : public fmm_q::Solver {
public:
    enum Mode {
        MODE_DEMOD_QR = 1,
        MODE_CSR_HUB = 2,
        MODE_DENSE_CACHE = 3,
        MODE_DENSE_MF = 4
    };

    RefStrongSolver(const fmm_q::MediumView& m, float tol, int32_t num_threads)
        : N_(m.N), Dp_(m.Dp), C_(m.C),
          beta_(m.beta), sigma_(m.sigma), tau_(m.tau), gamma_max_(m.gamma_max),
          tol_(tol), num_threads_(std::max(1, num_threads)) {
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads_);
#endif
        P_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Pt_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Om_soa_.resize(static_cast<size_t>(Dp_) * N_);
        P64_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Pt64_soa_.resize(static_cast<size_t>(Dp_) * N_);
        Om64_soa_.resize(static_cast<size_t>(Dp_) * N_);
        p_mean_.assign(Dp_, 0.0);
        for (int32_t i = 0; i < N_; ++i) {
            for (int32_t d = 0; d < Dp_; ++d) {
                float pv = m.P[static_cast<size_t>(i) * Dp_ + d];
                float ov = m.Omega[static_cast<size_t>(i) * Dp_ + d];
                P_soa_[static_cast<size_t>(d) * N_ + i] = pv;
                Om_soa_[static_cast<size_t>(d) * N_ + i] = ov;
                P64_soa_[static_cast<size_t>(d) * N_ + i] = static_cast<double>(pv);
                Om64_soa_[static_cast<size_t>(d) * N_ + i] = static_cast<double>(ov);
                p_mean_[d] += static_cast<double>(pv);
            }
        }
        for (int32_t d = 0; d < Dp_; ++d) {
            p_mean_[d] /= static_cast<double>(std::max<int32_t>(1, N_));
            for (int32_t i = 0; i < N_; ++i) {
                double pt = P64_soa_[static_cast<size_t>(d) * N_ + i] - p_mean_[d];
                Pt64_soa_[static_cast<size_t>(d) * N_ + i] = pt;
                Pt_soa_[static_cast<size_t>(d) * N_ + i] = static_cast<float>(pt);
            }
        }

        Phi_.assign(m.Phi, m.Phi + N_);
        Length_.assign(m.Length, m.Length + N_);
        Length2_.resize(N_);
        Phi64_.resize(N_);
        CosPhi_.resize(N_);
        SinPhi_.resize(N_);
        CosPsi_.resize(N_);
        SinPsi_.resize(N_);
        CosTheta_.resize(N_);
        SinTheta_.resize(N_);
        Length2_64_.resize(N_);
        Gamma_.resize(N_);
        for (int32_t i = 0; i < N_; ++i) {
            Phi64_[i] = static_cast<double>(Phi_[i]);
            update_node_phases(i);
            double lv = static_cast<double>(Length_[i]);
            Length2_64_[i] = lv * lv;
            Length2_[i] = static_cast<float>(Length2_64_[i]);
            Gamma_[i] = static_cast<double>(m.Gamma[i]);
        }

        const size_t cc = static_cast<size_t>(C_) * C_;
        Ks_.resize(cc);
        Ks_T_.resize(cc);
        W_.resize(cc);
        for (int32_t r = 0; r < C_; ++r) {
            for (int32_t c = 0; c < C_; ++c) {
                double kv = static_cast<double>(m.Ks[static_cast<size_t>(r) * C_ + c]);
                Ks_[static_cast<size_t>(r) * C_ + c] = kv;
                Ks_T_[static_cast<size_t>(c) * C_ + r] = kv;
                W_[static_cast<size_t>(r) * C_ + c] = static_cast<double>(m.W[static_cast<size_t>(r) * C_ + c]);
            }
        }
        const size_t nc = static_cast<size_t>(N_) * C_;
        B_.resize(nc);
        for (size_t i = 0; i < nc; ++i) B_[i] = static_cast<double>(m.B[i]);

        u64_.resize(Dp_);
        u32_.resize(Dp_);
        double un2 = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            u64_[d] = static_cast<double>(m.EnvelopeAxis[d]);
            un2 += u64_[d] * u64_[d];
        }
        double inv_u = (un2 > 0.0) ? (1.0 / std::sqrt(un2)) : 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            u64_[d] *= inv_u;
            u32_[d] = static_cast<float>(u64_[d]);
        }

        probe_and_select_mode();
        if (!op_valid_) build_operator_for_lambda(0.0);
    }

    void solve(const fmm_q::PatchView& patch, float stretch_base, float feedback_gain,
               const float* X_in, float* Z_out) override {
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(num_threads_);
#endif
        if (patch.count > 0) {
            apply_patch_update(patch);
        }

        const size_t nc = static_cast<size_t>(N_) * C_;
        std::vector<double> X(nc);
        std::vector<double> G_diag(N_);
        double xsq = 0.0;
        for (int32_t i = 0; i < N_; ++i) {
            double rsq = 0.0;
            const size_t base = static_cast<size_t>(i) * C_;
            for (int32_t c = 0; c < C_; ++c) {
                double xv = static_cast<double>(X_in[base + c]);
                X[base + c] = xv;
                rsq += xv * xv;
            }
            xsq += rsq;
            G_diag[i] = Gamma_[i] * (0.25 + 0.75 * rsq / (static_cast<double>(C_) + rsq));
        }
        const double S_X = std::max(1.0, std::sqrt(xsq));

        const double lam0 = static_cast<double>(stretch_base);
        const double kappa = static_cast<double>(feedback_gain);
        std::vector<double> Z = X;

        if (kappa <= 0.0 || lam0 >= 1.0) {
            ensure_operator_lambda(lam0);
            solve_fixed_fast(lam0, X, G_diag, Z, tol_ * (high_cancel_ ? 0.04 : 0.14));
        } else {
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
                    const double* krow = Ks_T_.data() + static_cast<size_t>(c) * C_;
                    double s = 0.0;
                    for (int32_t k = 0; k < C_; ++k) s += X[base + k] * krow[k];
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

            const double tight_tol = tol_ * 0.04;
            const double stop_h = 5e-5 * tol_;
            std::vector<double> warm_Z = X;
            auto eval_pt = [&](double lam, double inner_rel, std::vector<double>& Z_out_v) -> double {
                ensure_operator_lambda(lam);
                Z_out_v = warm_Z;
                solve_fixed_fast(lam, X, G_diag, Z_out_v, inner_rel);
                warm_Z = Z_out_v;
                return lam - eval_fb(Z_out_v);
            };

            std::vector<double> Z_cur;
            double lo = lam0;
            double h_lo = eval_pt(lo, std::min(0.20 * tol_, 1e-3), Z_cur);
            if (std::abs(h_lo) <= stop_h) {
                eval_pt(lo, tight_tol, Z);
            } else {
                // Fixed-point probe lam1 = f(Z(lam0)) usually brackets root immediately without wasting hi=1.0!
                double x1 = std::clamp(eval_fb(Z_cur), lo + 1e-4, 1.0);
                double h1 = eval_pt(x1, tight_tol, Z_cur);
                double hi = 1.0, h_hi = 0.0;
                bool solved_root = false;
                if (std::abs(h1) <= stop_h) {
                    Z = std::move(Z_cur);
                    solved_root = true;
                } else if (h1 > 0.0) {
                    hi = x1;
                    h_hi = h1;
                } else {
                    lo = x1;
                    h_lo = h1;
                    h_hi = eval_pt(hi, std::min(0.20 * tol_, 1e-3), Z_cur);
                    if (std::abs(h_hi) <= stop_h) {
                        eval_pt(hi, tight_tol, Z);
                        solved_root = true;
                    }
                }
                if (!solved_root) {
                    int prev_side = 0;
                    int slow = 0;
                    double last_lam = x1;
                    for (int it = 0; it < 16; ++it) {
                        double w = hi - lo;
                        double mid = (h_hi != h_lo) ? (lo - h_lo * w / (h_hi - h_lo)) : (lo + 0.5 * w);
                        if (slow >= 3 || !(lo < mid && mid < hi)) {
                            mid = lo + 0.5 * w;
                            slow = 0;
                        }
                        double hm = eval_pt(mid, tight_tol, Z_cur);
                        Z = Z_cur;
                        last_lam = mid;
                        if (std::abs(hm) <= stop_h || w <= 2e-6) break;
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
                    (void)last_lam;
                }
            }
        }

        for (size_t i = 0; i < nc; ++i) Z_out[i] = static_cast<float>(Z[i]);
    }

private:
    struct Block {
        int32_t start = 0;
        int32_t end = 0;
        double center[32] = {0};
        double radius = 0.0;
        double max_len = 0.0;
    };

    inline void update_node_phases(int32_t i) {
        double op = 0.0;
        for (int32_t d = 0; d < Dp_; ++d) {
            op += Om64_soa_[static_cast<size_t>(d) * N_ + i] * Pt64_soa_[static_cast<size_t>(d) * N_ + i];
        }
        const double phi = Phi64_[i];
        const double psi = phi - op;
        const double th  = phi - 0.5 * op;
        CosPhi_[i] = std::cos(phi);
        SinPhi_[i] = std::sin(phi);
        CosPsi_[i] = std::cos(psi);
        SinPsi_[i] = std::sin(psi);
        CosTheta_[i] = std::cos(th);
        SinTheta_[i] = std::sin(th);
    }

    void probe_and_select_mode() {
        const int32_t ns = std::min<int32_t>(64, N_);
        sample_rows_.resize(ns);
        for (int32_t k = 0; k < ns; ++k) {
            sample_rows_[k] = static_cast<int32_t>((static_cast<int64_t>(k) * N_) / ns);
        }

        // Detect Hubs FIRST from Length scale tail so background sparsity excludes Hub cross-edges!
        std::vector<float> len_sorted = Length_;
        std::nth_element(len_sorted.begin(), len_sorted.begin() + N_ / 2, len_sorted.end());
        float med_L = len_sorted[N_ / 2];
        hub_nodes_.clear();
        bg_nodes_.clear();
        is_hub_.assign(N_, 0);
        for (int32_t i = 0; i < N_; ++i) {
            if (Length_[i] > 1.75f * med_L) {
                hub_nodes_.push_back(i);
                is_hub_[i] = 1;
            } else {
                bg_nodes_.push_back(i);
            }
        }
        if (hub_nodes_.empty() || static_cast<double>(hub_nodes_.size()) > 0.08 * N_) {
            hub_nodes_.clear();
            is_hub_.assign(N_, 0);
            bg_nodes_.resize(N_);
            std::iota(bg_nodes_.begin(), bg_nodes_.end(), 0);
        }

        std::vector<double> cancel_ratios(ns, 1.0);
        double bg_active_sum = 0.0;
        int32_t bg_sample_cnt = 0;
        const double entry_rel_cut = std::min(1e-4, 0.04 * static_cast<double>(tol_));

        #pragma omp parallel for schedule(static) reduction(+:bg_active_sum,bg_sample_cnt)
        for (int32_t si = 0; si < ns; ++si) {
            const int32_t i = sample_rows_[si];
            double pi[32], omi[32];
            for (int32_t d = 0; d < Dp_; ++d) {
                pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                omi[d] = Om64_soa_[static_cast<size_t>(d) * N_ + i];
            }
            const double ph_i = Phi64_[i], l2_i = Length2_64_[i];
            double dsum = 0.0, c_sum = 0.0, c_abs_sum = 0.0;
            std::vector<double> row_a(N_, 0.0);
            for (int32_t j = 0; j < N_; ++j) {
                if (i == j) continue;
                double d2 = 0.0, wc = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double diff = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                    d2 += diff * diff;
                    wc += omi[d] * diff;
                }
                double a = std::exp(-d2 / (l2_i + Length2_64_[j]));
                row_a[j] = a;
                dsum += a;
                double cval = a * std::cos(wc + (ph_i - Phi64_[j]));
                c_sum += cval;
                c_abs_sum += std::abs(cval);
            }
            cancel_ratios[si] = c_abs_sum / (std::abs(c_sum) + 1e-12);
            if (!is_hub_[i]) {
                double thr = entry_rel_cut * (static_cast<double>(beta_) + dsum) / std::sqrt(static_cast<double>(N_));
                int32_t cnt = 0;
                for (int32_t j = 0; j < N_; ++j) if (!is_hub_[j] && row_a[j] > thr) ++cnt;
                bg_active_sum += static_cast<double>(cnt) / static_cast<double>(std::max<size_t>(1, bg_nodes_.size()));
                bg_sample_cnt += 1;
            }
        }

        std::sort(cancel_ratios.begin(), cancel_ratios.end());
        high_cancel_ = (cancel_ratios[ns / 2] >= 6.0);
        // Disable hubs on high-cancellation regime if tiny/unnecessary so CSR handles exact FP64 rows cleanly
        if (high_cancel_ && hub_nodes_.size() > static_cast<size_t>(0.02 * N_)) {
            hub_nodes_.clear();
            is_hub_.assign(N_, 0);
            bg_nodes_.resize(N_);
            std::iota(bg_nodes_.begin(), bg_nodes_.end(), 0);
        }
        double avg_active_frac = (bg_sample_cnt > 0) ? (bg_active_sum / static_cast<double>(bg_sample_cnt)) : 1.0;

        // Priority 1: Entry-level CSR + Hub for genuinely sparse or high-cancellation clustered graphs
        // FP32 CSR entries with FP64 row accumulation achieve ~1e-7 * kappa_cancel (~4e-6 << 2e-4 tol) at 12 B/nnz!
        const bool use_fp64_csr = high_cancel_ && (static_cast<double>(tol_) < 1e-4);
        const size_t csr_elem_bytes = use_fp64_csr ? 20ull : 12ull;
        const size_t hub_elem_bytes = use_fp64_csr ? 8ull : 4ull;
        const uint64_t est_hub_bytes = 3ull * static_cast<uint64_t>(hub_nodes_.size()) * static_cast<uint64_t>(N_) * hub_elem_bytes;
        const uint64_t est_csr_bytes =
            static_cast<uint64_t>(avg_active_frac * static_cast<double>(bg_nodes_.size()) * static_cast<double>(bg_nodes_.size())) * csr_elem_bytes
            + est_hub_bytes;
        if (avg_active_frac <= 0.16 && est_csr_bytes <= 740ull * 1024 * 1024) {
            build_kd_blocks();
            mode_ = MODE_CSR_HUB;
            return;
        }

        // Priority 2: Double-Demodulated Orthonormalized Oversampled RRQR Pseudoskeleton!
        // Probed adaptively at lambda=0.0 with fast abort on truly incompressible high-D cores.
        if (!high_cancel_) {
            std::vector<int32_t> probe_sub;
            const int32_t np = std::min<int32_t>(24, ns);
            probe_sub.reserve(np);
            for (int32_t k = 0; k < np; ++k) probe_sub.push_back(sample_rows_[(k * ns) / np]);

            const double s_weight = std::max(1.0, 0.30 * static_cast<double>(sigma_));
            const double accept_thr = 0.32 * static_cast<double>(tol_);
            for (int32_t r_try : {72, 144, 224, 320}) {
                // Keep temporary QR allocation comfortably inside 1024 MiB limit
                if (static_cast<uint64_t>(r_try) * static_cast<uint64_t>(N_) * 24ull > 340ull * 1024 * 1024) break;
                if (r_try >= 224 && avg_active_frac <= 0.35 && est_csr_bytes <= 220ull * 1024 * 1024) {
                    break;
                }
                int32_t r = std::min<int32_t>(r_try, std::max<int32_t>(32, N_ / 5));
                int32_t s = std::min<int32_t>(N_, r + std::max<int32_t>(32, r / 3));
                select_landmarks_qr(r, s);
                double ec = 1e9, es = 1e9;
                if (test_demod_qr_accuracy(0.0, probe_sub, ec, es)) {
                    double eff_err = std::max(ec, es * s_weight);
                    if (eff_err <= accept_thr) {
                        mode_ = MODE_DEMOD_QR;
                        op_lambda_ = 0.0;
                        op_valid_ = true;
                        return;
                    }
                    // Fast reject truly incompressible high-D cores without killing 12-16 cluster media!
                    if (r_try == 72 && ec > 0.38) break;
                    if (r_try == 144 && ec > 0.16) break;
                    if (r_try == 224 && ec > 0.06) break;
                } else {
                    break;
                }
            }
            clear_demod_qr();
        }

        // Priority 3: Moderate-sparsity CSR + Hub if comfortably within RAM budget
        if (avg_active_frac <= 0.45 && est_csr_bytes <= 600ull * 1024 * 1024) {
            build_kd_blocks();
            mode_ = MODE_CSR_HUB;
            return;
        }

        // Priority 4: Dense FP32 kernel cache if it fits comfortably in budget (<= 384 MiB, i.e., N <= 7000)
        const uint64_t dense_cache_bytes = 2ull * static_cast<uint64_t>(N_) * static_cast<uint64_t>(N_) * sizeof(float);
        if (!high_cancel_ && dense_cache_bytes <= 384ull * 1024 * 1024) {
            mode_ = MODE_DENSE_CACHE;
            return;
        }

        // Priority 5: Zero-contention AVX-512/AVX2 tiled matrix-free (for large incompressible cores)
        mode_ = MODE_DENSE_MF;
    }

    void clear_demod_qr() {
        std::vector<float>().swap(cur_Qc_re_);
        std::vector<float>().swap(cur_Qc_im_);
        std::vector<float>().swap(cur_Vc_re_);
        std::vector<float>().swap(cur_Vc_im_);
        std::vector<float>().swap(cur_Qs_re_);
        std::vector<float>().swap(cur_Qs_im_);
        std::vector<Cpx>().swap(cur_Gc_);
        std::vector<Cpx>().swap(cur_Hs_);
        cur_kc_ = 0;
        cur_kv_ = 0;
        cur_ks_ = 0;
    }

    // Farthest-point selection in smooth (P, Omega, Length) space:
    // col_lm_ has first r landmarks; row_lm_ has all s >= 2r oversampled landmarks (superset of col_lm_).
    void select_landmarks_qr(int32_t r, int32_t s) {
        r = std::min(r, N_);
        s = std::min(std::max(r, s), N_);
        col_lm_.clear();
        row_lm_.clear();
        col_lm_.reserve(r);
        row_lm_.reserve(s);

        // Normalize feature scales for rotation-invariant farthest-point metric
        double p_var = 0.0, om_var = 0.0, l_var = 0.0;
        double l_mean = 0.0;
        for (int32_t i = 0; i < N_; ++i) l_mean += Length_[i];
        l_mean /= static_cast<double>(std::max<int32_t>(1, N_));
        for (int32_t i = 0; i < N_; ++i) {
            for (int32_t d = 0; d < Dp_; ++d) {
                double pt = Pt64_soa_[static_cast<size_t>(d) * N_ + i];
                double om = Om64_soa_[static_cast<size_t>(d) * N_ + i];
                p_var += pt * pt;
                om_var += om * om;
            }
            double dl = Length_[i] - l_mean;
            l_var += dl * dl;
        }
        const double inv_pv = 1.0 / std::max(1e-6, p_var / static_cast<double>(N_));
        const double inv_ov = 0.5 / std::max(1e-6, om_var / static_cast<double>(N_));
        const double inv_lv = 0.5 / std::max(1e-6, l_var / static_cast<double>(N_));

        std::vector<uint8_t> picked(N_, 0);
        if (!hub_nodes_.empty()) {
            int32_t h_take = std::min<int32_t>(static_cast<int32_t>(hub_nodes_.size()), r / 4);
            for (int32_t k = 0; k < h_take; ++k) {
                int32_t idx = hub_nodes_[(static_cast<size_t>(k) * hub_nodes_.size()) / h_take];
                if (!picked[idx]) { picked[idx] = 1; row_lm_.push_back(idx); }
            }
        }
        if (row_lm_.empty()) { picked[0] = 1; row_lm_.push_back(0); }

        std::vector<double> min_d2(N_, 1e300);
        auto update_min = [&](int32_t piv) {
            double pp[32], op[32];
            for (int32_t d = 0; d < Dp_; ++d) {
                pp[d] = P64_soa_[static_cast<size_t>(d) * N_ + piv];
                op[d] = Om64_soa_[static_cast<size_t>(d) * N_ + piv];
            }
            double lp = Length_[piv];
            #pragma omp parallel for schedule(static) if(N_ > 16384)
            for (int32_t i = 0; i < N_; ++i) {
                double dp2 = 0.0, dw2 = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double dp = P64_soa_[static_cast<size_t>(d) * N_ + i] - pp[d];
                    double dw = Om64_soa_[static_cast<size_t>(d) * N_ + i] - op[d];
                    dp2 += dp * dp;
                    dw2 += dw * dw;
                }
                double dl = Length_[i] - lp;
                double d2 = dp2 * inv_pv + dw2 * inv_ov + dl * dl * inv_lv;
                if (d2 < min_d2[i]) min_d2[i] = d2;
            }
        };
        for (int32_t piv : row_lm_) update_min(piv);
        while (static_cast<int32_t>(row_lm_.size()) < s) {
            int32_t best = 0;
            double bd = -1.0;
            for (int32_t i = 0; i < N_; ++i) {
                if (!picked[i] && min_d2[i] > bd) { bd = min_d2[i]; best = i; }
            }
            picked[best] = 1;
            row_lm_.push_back(best);
            update_min(best);
        }
        col_lm_.assign(row_lm_.begin(), row_lm_.begin() + r);
    }

    // Build Double-Demodulated Two-Sided Orthonormalized Oversampled RRQR Pseudoskeleton!
    //   E   ≈ Q_E H_E Q_E^T   (symmetric; O(N*r) degrees, ZERO N*s scans!)
    //   K^C ≈ Q_C G_C V_C^H   (two-sided; reuses E_cols, core G_C = M_CL * K^C[J,J] * M_CR^H in O(s^3)!)
    //   K^S ≈ Q_S H_S Q_S^H   (strictly Hermitian; reuses E_cols, core H_S = M_S * K^S[J,J] * M_S^H in O(s^3)!)
    bool build_demod_qr(double lambda) {
        clear_demod_qr(); // Free old factor arrays BEFORE allocating new temporary column matrices!
        const int32_t n = N_, dp = Dp_;
        const int32_t r = static_cast<int32_t>(col_lm_.size());
        const int32_t s = static_cast<int32_t>(row_lm_.size());
        if (r <= 0 || s < r) return false;
        const float lam_f = static_cast<float>(lambda);
        const float* P32 = P_soa_.data();
        const float* Pt32 = Pt_soa_.data();
        const float* Om32 = Om_soa_.data();
        const float* L2_32 = Length2_.data();
        const float* uv32 = u32_.data();

        // ---- Step 1: Envelope E(:, I) with AVX2 exp -> Q_E -> H_E = M_E E_JJ M_E^T -> O(N*r) degrees ----
        std::vector<double> E_cols(static_cast<size_t>(r) * n);
        #pragma omp parallel for schedule(static)
        for (int32_t l = 0; l < r; ++l) {
            const int32_t j = col_lm_[l];
            float pj[32];
            for (int32_t d = 0; d < dp; ++d) pj[d] = P32[static_cast<size_t>(d) * n + j];
            const float l2j = L2_32[j];
            double* dst = E_cols.data() + static_cast<size_t>(l) * n;
            int32_t i = 0;
#if defined(__AVX2__) && defined(__FMA__)
            const __m256 vlam = _mm256_set1_ps(lam_f);
            const __m256 vl2j = _mm256_set1_ps(l2j);
            const __m256 vzero = _mm256_setzero_ps();
            for (; i + 8 <= n; i += 8) {
                __m256 d2 = vzero, ud = vzero;
                for (int32_t d = 0; d < dp; ++d) {
                    __m256 df = _mm256_sub_ps(_mm256_set1_ps(pj[d]), _mm256_loadu_ps(P32 + static_cast<size_t>(d) * n + i));
                    d2 = _mm256_fmadd_ps(df, df, d2);
                    ud = _mm256_fmadd_ps(_mm256_set1_ps(uv32[d]), df, ud);
                }
                __m256 arg = _mm256_sub_ps(
                    vzero,
                    _mm256_div_ps(_mm256_fmadd_ps(vlam, _mm256_mul_ps(ud, ud), d2),
                                  _mm256_add_ps(_mm256_loadu_ps(L2_32 + i), vl2j)));
                __m256 ev = avx2_exp_neg_ps(arg);
                _mm256_storeu_pd(dst + i, _mm256_cvtps_pd(_mm256_castps256_ps128(ev)));
                _mm256_storeu_pd(dst + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(ev, 1)));
            }
#endif
            for (; i < n; ++i) {
                float d2 = 0.0f, ud = 0.0f;
                for (int32_t d = 0; d < dp; ++d) {
                    float df = pj[d] - P32[static_cast<size_t>(d) * n + i];
                    d2 += df * df; ud += uv32[d] * df;
                }
                dst[i] = static_cast<double>(simd_exp_neg_f32(-(d2 + lam_f * ud * ud) / (L2_32[i] + l2j)));
            }
            dst[j] = 1.0;
        }

        std::vector<double> Q_E;
        int32_t ke = 0;
        real_cholqr2(n, r, E_cols, Q_E, ke, 1e-11);
        if (ke <= 0) return false;

        std::vector<double> Q_EJ(static_cast<size_t>(s) * ke);
        for (int32_t a = 0; a < s; ++a) {
            const double* qrow = Q_E.data() + static_cast<size_t>(row_lm_[a]) * ke;
            for (int32_t c = 0; c < ke; ++c) Q_EJ[static_cast<size_t>(a) * ke + c] = qrow[c];
        }
        std::vector<double> pinv_E;
        if (!real_rrqr_pinv(s, ke, Q_EJ, pinv_E, 1e-11)) return false;

        // Precompute s x s envelope block E_JJ (reused for K^C_JJ and K^S_JJ too!)
        std::vector<double> E_JJ(static_cast<size_t>(s) * s);
        std::vector<double> row_p(static_cast<size_t>(s) * dp);
        std::vector<double> row_pt(static_cast<size_t>(s) * dp);
        std::vector<double> row_om(static_cast<size_t>(s) * dp);
        std::vector<double> row_l2(s);
        for (int32_t a = 0; a < s; ++a) {
            const int32_t ia = row_lm_[a];
            for (int32_t d = 0; d < dp; ++d) {
                row_p[static_cast<size_t>(a) * dp + d] = P64_soa_[static_cast<size_t>(d) * n + ia];
                row_pt[static_cast<size_t>(a) * dp + d] = Pt64_soa_[static_cast<size_t>(d) * n + ia];
                row_om[static_cast<size_t>(a) * dp + d] = Om64_soa_[static_cast<size_t>(d) * n + ia];
            }
            row_l2[a] = Length2_64_[ia];
        }
        #pragma omp parallel for schedule(static)
        for (int32_t a = 0; a < s; ++a) {
            const double* pa = row_p.data() + static_cast<size_t>(a) * dp;
            const double l2a = row_l2[a];
            E_JJ[static_cast<size_t>(a) * s + a] = 1.0;
            for (int32_t b = a + 1; b < s; ++b) {
                const double* pb = row_p.data() + static_cast<size_t>(b) * dp;
                double d2 = 0.0, ud = 0.0;
                for (int32_t d = 0; d < dp; ++d) {
                    double df = pb[d] - pa[d];
                    d2 += df * df; ud += u64_[d] * df;
                }
                double ev = std::exp(-(d2 + lambda * ud * ud) / (l2a + row_l2[b]));
                E_JJ[static_cast<size_t>(a) * s + b] = ev;
                E_JJ[static_cast<size_t>(b) * s + a] = ev;
            }
        }

        // q_sum = Q_E^T * 1_N [ke];  w_deg = pinv_E * (E_JJ * (pinv_E^T * q_sum))!
        std::vector<double> q_sum(ke, 0.0);
        for (int32_t i = 0; i < n; ++i) {
            const double* qrow = Q_E.data() + static_cast<size_t>(i) * ke;
            for (int32_t c = 0; c < ke; ++c) q_sum[c] += qrow[c];
        }
        std::vector<double> t1(s, 0.0), t2(s, 0.0), w_deg(ke, 0.0);
        for (int32_t c = 0; c < ke; ++c) {
            const double qs = q_sum[c];
            const double* mc = pinv_E.data() + static_cast<size_t>(c) * s;
            for (int32_t a = 0; a < s; ++a) t1[a] += mc[a] * qs;
        }
        for (int32_t a = 0; a < s; ++a) {
            double sm = 0.0;
            const double* er = E_JJ.data() + static_cast<size_t>(a) * s;
            for (int32_t b = 0; b < s; ++b) sm += er[b] * t1[b];
            t2[a] = sm;
        }
        for (int32_t c = 0; c < ke; ++c) {
            double sm = 0.0;
            const double* mc = pinv_E.data() + static_cast<size_t>(c) * s;
            for (int32_t a = 0; a < s; ++a) sm += mc[a] * t2[a];
            w_deg[c] = sm;
        }

        isq64_.resize(n);
        isq32_.resize(n);
        cur_eta_ = 0.0;
        #pragma omp parallel for schedule(static) reduction(max:cur_eta_)
        for (int32_t i = 0; i < n; ++i) {
            const double* qrow = Q_E.data() + static_cast<size_t>(i) * ke;
            double d_est = -1.0;
            for (int32_t c = 0; c < ke; ++c) d_est += qrow[c] * w_deg[c];
            if (d_est < 0.0) d_est = 0.0;
            double si = static_cast<double>(beta_) + d_est;
            isq64_[i] = 1.0 / std::sqrt(si);
            isq32_[i] = static_cast<float>(isq64_[i]);
            cur_eta_ = std::max(cur_eta_, d_est / si);
        }
        std::vector<double>().swap(Q_E);
        std::vector<double> row_isq(s);
        for (int32_t a = 0; a < s; ++a) row_isq[a] = isq64_[row_lm_[a]];

        // ---- Step 2: Double-demodulated K^C ≈ Q_C * G_C * V_C^H (sequential Q_C then V_C to halve peak RAM!) ----
        {
            std::vector<Cpx> Q_CJ, V_CJ;
            int32_t kc = 0, kv = 0;
            {
                std::vector<double> Kc_re(static_cast<size_t>(r) * n), Kc_im(static_cast<size_t>(r) * n);
                #pragma omp parallel for schedule(static)
                for (int32_t l = 0; l < r; ++l) {
                    const int32_t j = col_lm_[l];
                    float ptj[32];
                    for (int32_t d = 0; d < dp; ++d) ptj[d] = Pt32[static_cast<size_t>(d) * n + j];
                    const float isqj = isq32_[j];
                    const double* ecol = E_cols.data() + static_cast<size_t>(l) * n;
                    double* dcr = Kc_re.data() + static_cast<size_t>(l) * n;
                    double* dci = Kc_im.data() + static_cast<size_t>(l) * n;
                    int32_t i = 0;
#if defined(__AVX2__) && defined(__FMA__)
                    const __m256 visqj = _mm256_set1_ps(isqj);
                    const __m256 vzero = _mm256_setzero_ps();
                    for (; i + 8 <= n; i += 8) {
                        __m256 ph_c = vzero;
                        for (int32_t d = 0; d < dp; ++d) {
                            ph_c = _mm256_fmadd_ps(_mm256_loadu_ps(Om32 + static_cast<size_t>(d) * n + i), _mm256_set1_ps(ptj[d]), ph_c);
                        }
                        __m128 ev_lo = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i));
                        __m128 ev_hi = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i + 4));
                        __m256 ev = _mm256_insertf128_ps(_mm256_castps128_ps256(ev_lo), ev_hi, 1);
                        __m256 amp = _mm256_mul_ps(ev, _mm256_mul_ps(_mm256_loadu_ps(isq32_.data() + i), visqj));
                        __m256 sc, cc;
                        avx2_sincos_ps(ph_c, sc, cc);
                        __m256 vcr = _mm256_mul_ps(amp, cc), vci = _mm256_mul_ps(amp, sc);
                        _mm256_storeu_pd(dcr + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vcr)));
                        _mm256_storeu_pd(dcr + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vcr, 1)));
                        _mm256_storeu_pd(dci + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vci)));
                        _mm256_storeu_pd(dci + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vci, 1)));
                    }
#endif
                    for (; i < n; ++i) {
                        float amp = static_cast<float>(ecol[i]) * isq32_[i] * isqj;
                        float ph_c = 0.0f;
                        for (int32_t d = 0; d < dp; ++d) ph_c += Om32[static_cast<size_t>(d) * n + i] * ptj[d];
                        float sc, cc;
                        simd_sincos_f32(ph_c, sc, cc);
                        dcr[i] = static_cast<double>(amp * cc);
                        dci[i] = static_cast<double>(amp * sc);
                    }
                }
                complex_cholqr2(n, r, Kc_re, Kc_im, row_lm_, cur_Qc_re_, cur_Qc_im_, Q_CJ, kc, 1e-11);
            }
            {
                std::vector<double> KcH_re(static_cast<size_t>(r) * n), KcH_im(static_cast<size_t>(r) * n);
                #pragma omp parallel for schedule(static)
                for (int32_t l = 0; l < r; ++l) {
                    const int32_t j = col_lm_[l];
                    float omj[32];
                    for (int32_t d = 0; d < dp; ++d) omj[d] = Om32[static_cast<size_t>(d) * n + j];
                    const float isqj = isq32_[j];
                    const double* ecol = E_cols.data() + static_cast<size_t>(l) * n;
                    double* drr = KcH_re.data() + static_cast<size_t>(l) * n;
                    double* dri = KcH_im.data() + static_cast<size_t>(l) * n;
                    int32_t i = 0;
#if defined(__AVX2__) && defined(__FMA__)
                    const __m256 visqj = _mm256_set1_ps(isqj);
                    const __m256 vzero = _mm256_setzero_ps();
                    for (; i + 8 <= n; i += 8) {
                        __m256 ph_r = vzero;
                        for (int32_t d = 0; d < dp; ++d) {
                            ph_r = _mm256_fmadd_ps(_mm256_set1_ps(omj[d]), _mm256_loadu_ps(Pt32 + static_cast<size_t>(d) * n + i), ph_r);
                        }
                        __m128 ev_lo = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i));
                        __m128 ev_hi = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i + 4));
                        __m256 ev = _mm256_insertf128_ps(_mm256_castps128_ps256(ev_lo), ev_hi, 1);
                        __m256 amp = _mm256_mul_ps(ev, _mm256_mul_ps(_mm256_loadu_ps(isq32_.data() + i), visqj));
                        __m256 sr, cr;
                        avx2_sincos_ps(ph_r, sr, cr);
                        __m256 vrr = _mm256_mul_ps(amp, cr), vri = _mm256_sub_ps(vzero, _mm256_mul_ps(amp, sr));
                        _mm256_storeu_pd(drr + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vrr)));
                        _mm256_storeu_pd(drr + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vrr, 1)));
                        _mm256_storeu_pd(dri + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vri)));
                        _mm256_storeu_pd(dri + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vri, 1)));
                    }
#endif
                    for (; i < n; ++i) {
                        float amp = static_cast<float>(ecol[i]) * isq32_[i] * isqj;
                        float ph_r = 0.0f;
                        for (int32_t d = 0; d < dp; ++d) ph_r += omj[d] * Pt32[static_cast<size_t>(d) * n + i];
                        float sr, cr;
                        simd_sincos_f32(ph_r, sr, cr);
                        drr[i] = static_cast<double>(amp * cr);
                        dri[i] = static_cast<double>(-amp * sr);
                    }
                }
                complex_cholqr2(n, r, KcH_re, KcH_im, row_lm_, cur_Vc_re_, cur_Vc_im_, V_CJ, kv, 1e-11);
            }
            if (kc <= 0 || kv <= 0) return false;
            cur_kc_ = kc;
            cur_kv_ = kv;

            std::vector<Cpx> M_CL, M_CR;
            if (!complex_rrqr_pinv(s, kc, Q_CJ, M_CL, 1e-10)) return false;
            if (!complex_rrqr_pinv(s, kv, V_CJ, M_CR, 1e-10)) return false;

            // Core G_C = M_CL * K^C[J, J] * M_CR^H  (ONLY s x s, independent of N!)
            std::vector<Cpx> KC_JJ(static_cast<size_t>(s) * s);
            #pragma omp parallel for schedule(static)
            for (int32_t a = 0; a < s; ++a) {
                const double* oma = row_om.data() + static_cast<size_t>(a) * dp;
                const double isqa = row_isq[a];
                for (int32_t b = 0; b < s; ++b) {
                    const double* ptb = row_pt.data() + static_cast<size_t>(b) * dp;
                    double ph = 0.0;
                    for (int32_t d = 0; d < dp; ++d) ph += oma[d] * ptb[d];
                    double amp = E_JJ[static_cast<size_t>(a) * s + b] * isqa * row_isq[b];
                    KC_JJ[static_cast<size_t>(a) * s + b] = {amp * std::cos(ph), amp * std::sin(ph)};
                }
            }
            std::vector<Cpx> Tmp(static_cast<size_t>(kc) * s, {0.0, 0.0});
            #pragma omp parallel for schedule(static)
            for (int32_t c = 0; c < kc; ++c) {
                const Cpx* ml = M_CL.data() + static_cast<size_t>(c) * s;
                Cpx* tr = Tmp.data() + static_cast<size_t>(c) * s;
                for (int32_t a = 0; a < s; ++a) {
                    const Cpx mla = ml[a];
                    const Cpx* kr = KC_JJ.data() + static_cast<size_t>(a) * s;
                    for (int32_t b = 0; b < s; ++b) {
                        tr[b].re += mla.re * kr[b].re - mla.im * kr[b].im;
                        tr[b].im += mla.re * kr[b].im + mla.im * kr[b].re;
                    }
                }
            }
            cur_Gc_.assign(static_cast<size_t>(kc) * kv, {0.0, 0.0});
            #pragma omp parallel for schedule(static)
            for (int32_t c = 0; c < kc; ++c) {
                const Cpx* tr = Tmp.data() + static_cast<size_t>(c) * s;
                Cpx* gr = cur_Gc_.data() + static_cast<size_t>(c) * kv;
                for (int32_t d = 0; d < kv; ++d) {
                    const Cpx* mr = M_CR.data() + static_cast<size_t>(d) * s;
                    double sr = 0.0, si = 0.0;
                    for (int32_t b = 0; b < s; ++b) {
                        sr += tr[b].re * mr[b].re + tr[b].im * mr[b].im;
                        si += tr[b].im * mr[b].re - tr[b].re * mr[b].im;
                    }
                    gr[d] = {sr, si};
                }
            }
        }

        // ---- Step 3: Double-demodulated Hermitian K^S ≈ Q_S * H_S * Q_S^H (SoA Cholesky-QR2!) ----
        {
            std::vector<double> Ks_re(static_cast<size_t>(r) * n), Ks_im(static_cast<size_t>(r) * n);
            #pragma omp parallel for schedule(static)
            for (int32_t l = 0; l < r; ++l) {
                const int32_t j = col_lm_[l];
                float ptj[32], omj[32];
                for (int32_t d = 0; d < dp; ++d) {
                    ptj[d] = Pt32[static_cast<size_t>(d) * n + j];
                    omj[d] = Om32[static_cast<size_t>(d) * n + j];
                }
                const float isqj = isq32_[j];
                const double* ecol = E_cols.data() + static_cast<size_t>(l) * n;
                double* dsr = Ks_re.data() + static_cast<size_t>(l) * n;
                double* dsi = Ks_im.data() + static_cast<size_t>(l) * n;
                int32_t i = 0;
#if defined(__AVX2__) && defined(__FMA__)
                const __m256 visqj = _mm256_set1_ps(isqj);
                const __m256 vhalf = _mm256_set1_ps(0.5f);
                const __m256 vzero = _mm256_setzero_ps();
                for (; i + 8 <= n; i += 8) {
                    __m256 ph = vzero;
                    for (int32_t d = 0; d < dp; ++d) {
                        ph = _mm256_fmadd_ps(_mm256_loadu_ps(Om32 + static_cast<size_t>(d) * n + i), _mm256_set1_ps(ptj[d]), ph);
                        ph = _mm256_fnmadd_ps(_mm256_set1_ps(omj[d]), _mm256_loadu_ps(Pt32 + static_cast<size_t>(d) * n + i), ph);
                    }
                    ph = _mm256_mul_ps(ph, vhalf);
                    __m128 ev_lo = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i));
                    __m128 ev_hi = _mm256_cvtpd_ps(_mm256_loadu_pd(ecol + i + 4));
                    __m256 ev = _mm256_insertf128_ps(_mm256_castps128_ps256(ev_lo), ev_hi, 1);
                    __m256 amp = _mm256_mul_ps(ev, _mm256_mul_ps(_mm256_loadu_ps(isq32_.data() + i), visqj));
                    __m256 sv, cv;
                    avx2_sincos_ps(ph, sv, cv);
                    __m256 vr = _mm256_mul_ps(amp, cv), vi = _mm256_mul_ps(amp, sv);
                    _mm256_storeu_pd(dsr + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vr)));
                    _mm256_storeu_pd(dsr + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vr, 1)));
                    _mm256_storeu_pd(dsi + i, _mm256_cvtps_pd(_mm256_castps256_ps128(vi)));
                    _mm256_storeu_pd(dsi + i + 4, _mm256_cvtps_pd(_mm256_extractf128_ps(vi, 1)));
                }
#endif
                for (; i < n; ++i) {
                    float amp = static_cast<float>(ecol[i]) * isq32_[i] * isqj;
                    float ph = 0.0f;
                    for (int32_t d = 0; d < dp; ++d) {
                        ph += Om32[static_cast<size_t>(d) * n + i] * ptj[d] - omj[d] * Pt32[static_cast<size_t>(d) * n + i];
                    }
                    float sv, cv;
                    simd_sincos_f32(0.5f * ph, sv, cv);
                    dsr[i] = static_cast<double>(amp * cv);
                    dsi[i] = static_cast<double>(amp * sv);
                }
                dsr[j] = isq64_[j] * isq64_[j];
                dsi[j] = 0.0;
            }
            std::vector<double>().swap(E_cols);

            std::vector<Cpx> Q_SJ;
            int32_t ks = 0;
            complex_cholqr2(n, r, Ks_re, Ks_im, row_lm_, cur_Qs_re_, cur_Qs_im_, Q_SJ, ks, 1e-11);
            std::vector<double>().swap(Ks_re); std::vector<double>().swap(Ks_im);
            if (ks <= 0) return false;
            cur_ks_ = ks;

            std::vector<Cpx> M_S;
            if (!complex_rrqr_pinv(s, ks, Q_SJ, M_S, 1e-10)) return false;

            // Core H_S = M_S * K^S[J, J] * M_S^H  (ONLY s x s, strictly Hermitian!)
            std::vector<Cpx> KS_JJ(static_cast<size_t>(s) * s);
            #pragma omp parallel for schedule(static)
            for (int32_t a = 0; a < s; ++a) {
                const double* pta = row_pt.data() + static_cast<size_t>(a) * dp;
                const double* oma = row_om.data() + static_cast<size_t>(a) * dp;
                const double isqa = row_isq[a];
                KS_JJ[static_cast<size_t>(a) * s + a] = {isqa * isqa, 0.0};
                for (int32_t b = a + 1; b < s; ++b) {
                    const double* ptb = row_pt.data() + static_cast<size_t>(b) * dp;
                    const double* omb = row_om.data() + static_cast<size_t>(b) * dp;
                    double ph = 0.0;
                    for (int32_t d = 0; d < dp; ++d) ph += oma[d] * ptb[d] - omb[d] * pta[d];
                    ph *= 0.5;
                    double amp = E_JJ[static_cast<size_t>(a) * s + b] * isqa * row_isq[b];
                    Cpx v{amp * std::cos(ph), amp * std::sin(ph)};
                    KS_JJ[static_cast<size_t>(a) * s + b] = v;
                    KS_JJ[static_cast<size_t>(b) * s + a] = v.conj();
                }
            }
            std::vector<Cpx> Tmp(static_cast<size_t>(ks) * s, {0.0, 0.0});
            #pragma omp parallel for schedule(static)
            for (int32_t c = 0; c < ks; ++c) {
                const Cpx* ms = M_S.data() + static_cast<size_t>(c) * s;
                Cpx* tr = Tmp.data() + static_cast<size_t>(c) * s;
                for (int32_t a = 0; a < s; ++a) {
                    const Cpx msa = ms[a];
                    const Cpx* kr = KS_JJ.data() + static_cast<size_t>(a) * s;
                    for (int32_t b = 0; b < s; ++b) {
                        tr[b].re += msa.re * kr[b].re - msa.im * kr[b].im;
                        tr[b].im += msa.re * kr[b].im + msa.im * kr[b].re;
                    }
                }
            }
            cur_Hs_.assign(static_cast<size_t>(ks) * ks, {0.0, 0.0});
            #pragma omp parallel for schedule(static)
            for (int32_t a = 0; a < ks; ++a) {
                const Cpx* tr = Tmp.data() + static_cast<size_t>(a) * s;
                for (int32_t b = a; b < ks; ++b) {
                    const Cpx* mb = M_S.data() + static_cast<size_t>(b) * s;
                    double sr = 0.0, si = 0.0;
                    for (int32_t idx = 0; idx < s; ++idx) {
                        sr += tr[idx].re * mb[idx].re + tr[idx].im * mb[idx].im;
                        si += tr[idx].im * mb[idx].re - tr[idx].re * mb[idx].im;
                    }
                    if (a == b) {
                        cur_Hs_[static_cast<size_t>(a) * ks + a] = {sr, 0.0};
                    } else {
                        cur_Hs_[static_cast<size_t>(a) * ks + b] = {sr, si};
                        cur_Hs_[static_cast<size_t>(b) * ks + a] = {sr, -si};
                    }
                }
            }
        }
        return true;
    }

    bool test_demod_qr_accuracy(double lambda, const std::vector<int32_t>& sample_rows,
                                double& err_c_out, double& err_s_out) {
        if (!build_demod_qr(lambda)) {
            err_c_out = 1e9; err_s_out = 1e9;
            return false;
        }
        check_current_qr_accuracy(lambda, sample_rows, err_c_out, err_s_out);
        return true;
    }

    void check_current_qr_accuracy(double lambda, const std::vector<int32_t>& sample_rows,
                                   double& err_c_out, double& err_s_out) const {
        const int32_t K = 4;
        std::vector<double> V(static_cast<size_t>(N_) * K);
        for (int32_t i = 0; i < N_; ++i) {
            V[static_cast<size_t>(i) * K + 0] = 1.0;
            V[static_cast<size_t>(i) * K + 1] = std::cos(0.7 * i);
            V[static_cast<size_t>(i) * K + 2] = std::sin(1.3 * i);
            V[static_cast<size_t>(i) * K + 3] = ((i % 2) ? 1.0 : -1.0) * 0.5 + 0.5;
        }
        std::vector<double> CV_ap(V.size()), SV_ap(V.size());
        matvec_demod_qr_K(V.data(), CV_ap.data(), SV_ap.data(), K);

        double ec2 = 0.0, rc2 = 0.0, es2 = 0.0, rs2 = 0.0;
        const int32_t ns = static_cast<int32_t>(sample_rows.size());
        #pragma omp parallel for schedule(static) reduction(+:ec2,rc2,es2,rs2)
        for (int32_t si = 0; si < ns; ++si) {
            const int32_t i = sample_rows[si];
            double pi[32], omi[32];
            for (int32_t d = 0; d < Dp_; ++d) {
                pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                omi[d] = Om64_soa_[static_cast<size_t>(d) * N_ + i];
            }
            double phi = Phi64_[i], l2i = Length2_64_[i];
            std::vector<double> env(N_, 0.0);
            double dsum = 0.0;
            for (int32_t j = 0; j < N_; ++j) {
                if (i == j) continue;
                double d2 = 0.0, ud = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                    d2 += df * df;
                    ud += u64_[d] * df;
                }
                double a = std::exp(-(d2 + lambda * ud * ud) / (l2i + Length2_64_[j]));
                env[j] = a;
                dsum += a;
            }
            double isqi = 1.0 / std::sqrt(static_cast<double>(beta_) + dsum);
            double ce[K] = {0}, se[K] = {0};
            for (int32_t j = 0; j < N_; ++j) {
                if (i == j) continue;
                double wc = 0.0, ws = 0.0;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                    wc += omi[d] * df;
                    ws += (omi[d] + Om64_soa_[static_cast<size_t>(d) * N_ + j]) * df;
                }
                double amp = env[j] * isqi * isq64_[j];
                double dph = phi - Phi64_[j];
                double cv = amp * std::cos(wc + dph);
                double sv = amp * std::sin(0.5 * ws + dph);
                const double* vj = V.data() + static_cast<size_t>(j) * K;
                for (int32_t k = 0; k < K; ++k) { ce[k] += cv * vj[k]; se[k] += sv * vj[k]; }
            }
            for (int32_t k = 0; k < K; ++k) {
                double dc = CV_ap[static_cast<size_t>(i) * K + k] - ce[k];
                double ds = SV_ap[static_cast<size_t>(i) * K + k] - se[k];
                ec2 += dc * dc; rc2 += ce[k] * ce[k];
                es2 += ds * ds; rs2 += se[k] * se[k];
            }
        }
        err_c_out = std::sqrt(ec2 / std::max(rc2, 1e-24));
        err_s_out = std::sqrt(es2 / std::max(rs2, 1e-24));
    }

    // Fast O(N * k * K) cache-friendly matvec using FP32 factors with FP64 accumulation!
    //   CV = Re(e^{i psi} Q_C G_C V_C^H (e^{-i phi} V)) - (1/s_i) V
    //   SV = Im(e^{i theta} Q_S H_S Q_S^H (e^{-i theta} V))
    void matvec_demod_qr_K(const double* V, double* CV, double* SV, int32_t K) const {
        const int32_t n = N_;
        const int32_t kc = cur_kc_;
        const int32_t kv = cur_kv_;
        const int32_t ks = cur_ks_;

        std::vector<double> Tc_re(static_cast<size_t>(kv) * K, 0.0);
        std::vector<double> Tc_im(static_cast<size_t>(kv) * K, 0.0);
        std::vector<double> Ts_re(static_cast<size_t>(ks) * K, 0.0);
        std::vector<double> Ts_im(static_cast<size_t>(ks) * K, 0.0);

        // Pass 1: Project into low-rank subspaces:
        //   Tc = V_C^H * (e^{-i phi} V),   Ts = Q_S^H * (e^{-i theta} V)
        #pragma omp parallel
        {
            std::vector<double> lcr(static_cast<size_t>(kv) * K, 0.0);
            std::vector<double> lci(static_cast<size_t>(kv) * K, 0.0);
            std::vector<double> lsr(static_cast<size_t>(ks) * K, 0.0);
            std::vector<double> lsi(static_cast<size_t>(ks) * K, 0.0);
            double wcr[64], wci[64], wsr[64], wsi[64];

            #pragma omp for schedule(static)
            for (int32_t j = 0; j < n; ++j) {
                const double cp = CosPhi_[j], sp = -SinPhi_[j];
                const double ct = CosTheta_[j], st = -SinTheta_[j];
                const double* vj = V + static_cast<size_t>(j) * K;
                for (int32_t c = 0; c < K; ++c) {
                    const double vjc = vj[c];
                    wcr[c] = cp * vjc; wci[c] = sp * vjc;
                    wsr[c] = ct * vjc; wsi[c] = st * vjc;
                }
                const float* vcr = cur_Vc_re_.data() + static_cast<size_t>(j) * kv;
                const float* vci = cur_Vc_im_.data() + static_cast<size_t>(j) * kv;
                for (int32_t a = 0; a < kv; ++a) {
                    // conj(V_C[j, a]) = (vr, -vi)
                    const double vr = static_cast<double>(vcr[a]);
                    const double vi = static_cast<double>(vci[a]);
                    double* dr = lcr.data() + static_cast<size_t>(a) * K;
                    double* di = lci.data() + static_cast<size_t>(a) * K;
                    for (int32_t c = 0; c < K; ++c) {
                        dr[c] += vr * wcr[c] + vi * wci[c];
                        di[c] += vr * wci[c] - vi * wcr[c];
                    }
                }
                const float* qsr = cur_Qs_re_.data() + static_cast<size_t>(j) * ks;
                const float* qsi = cur_Qs_im_.data() + static_cast<size_t>(j) * ks;
                for (int32_t a = 0; a < ks; ++a) {
                    const double qr = static_cast<double>(qsr[a]);
                    const double qi = static_cast<double>(qsi[a]);
                    double* dr = lsr.data() + static_cast<size_t>(a) * K;
                    double* di = lsi.data() + static_cast<size_t>(a) * K;
                    for (int32_t c = 0; c < K; ++c) {
                        dr[c] += qr * wsr[c] + qi * wsi[c];
                        di[c] += qr * wsi[c] - qi * wsr[c];
                    }
                }
            }
            #pragma omp critical
            {
                for (size_t i = 0; i < Tc_re.size(); ++i) { Tc_re[i] += lcr[i]; Tc_im[i] += lci[i]; }
                for (size_t i = 0; i < Ts_re.size(); ++i) { Ts_re[i] += lsr[i]; Ts_im[i] += lsi[i]; }
            }
        }

        // Core small products: Tc2 = G_C * Tc ([kc x kv] * [kv x K]), Ts2 = H_S * Ts ([ks x ks] * [ks x K])
        std::vector<double> Tc2_re(static_cast<size_t>(kc) * K, 0.0);
        std::vector<double> Tc2_im(static_cast<size_t>(kc) * K, 0.0);
        for (int32_t a = 0; a < kc; ++a) {
            const Cpx* gr = cur_Gc_.data() + static_cast<size_t>(a) * kv;
            double* or_ = Tc2_re.data() + static_cast<size_t>(a) * K;
            double* oi_ = Tc2_im.data() + static_cast<size_t>(a) * K;
            for (int32_t b = 0; b < kv; ++b) {
                const double gre = gr[b].re, gim = gr[b].im;
                const double* tr = Tc_re.data() + static_cast<size_t>(b) * K;
                const double* ti = Tc_im.data() + static_cast<size_t>(b) * K;
                for (int32_t c = 0; c < K; ++c) {
                    or_[c] += gre * tr[c] - gim * ti[c];
                    oi_[c] += gre * ti[c] + gim * tr[c];
                }
            }
        }

        std::vector<double> Ts2_re(static_cast<size_t>(ks) * K, 0.0);
        std::vector<double> Ts2_im(static_cast<size_t>(ks) * K, 0.0);
        for (int32_t a = 0; a < ks; ++a) {
            const Cpx* hr = cur_Hs_.data() + static_cast<size_t>(a) * ks;
            double* or_ = Ts2_re.data() + static_cast<size_t>(a) * K;
            double* oi_ = Ts2_im.data() + static_cast<size_t>(a) * K;
            for (int32_t b = 0; b < ks; ++b) {
                const double hre = hr[b].re, him = hr[b].im;
                const double* tr = Ts_re.data() + static_cast<size_t>(b) * K;
                const double* ti = Ts_im.data() + static_cast<size_t>(b) * K;
                for (int32_t c = 0; c < K; ++c) {
                    or_[c] += hre * tr[c] - him * ti[c];
                    oi_[c] += hre * ti[c] + him * tr[c];
                }
            }
        }

        // Pass 2: Reconstruct & re-modulate:
        //   CV = Re(e^{i psi} Q_C Tc2) - (1/s_i) V
        //   SV = Im(e^{i theta} Q_S Ts2)
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            double ycr[64] = {0}, yci[64] = {0}, ysr[64] = {0}, ysi[64] = {0};
            const float* qcr = cur_Qc_re_.data() + static_cast<size_t>(i) * kc;
            const float* qci = cur_Qc_im_.data() + static_cast<size_t>(i) * kc;
            for (int32_t a = 0; a < kc; ++a) {
                const double qr = static_cast<double>(qcr[a]);
                const double qi = static_cast<double>(qci[a]);
                const double* tr = Tc2_re.data() + static_cast<size_t>(a) * K;
                const double* ti = Tc2_im.data() + static_cast<size_t>(a) * K;
                for (int32_t c = 0; c < K; ++c) {
                    ycr[c] += qr * tr[c] - qi * ti[c];
                    yci[c] += qr * ti[c] + qi * tr[c];
                }
            }
            const float* qsr = cur_Qs_re_.data() + static_cast<size_t>(i) * ks;
            const float* qsi = cur_Qs_im_.data() + static_cast<size_t>(i) * ks;
            for (int32_t a = 0; a < ks; ++a) {
                const double qr = static_cast<double>(qsr[a]);
                const double qi = static_cast<double>(qsi[a]);
                const double* tr = Ts2_re.data() + static_cast<size_t>(a) * K;
                const double* ti = Ts2_im.data() + static_cast<size_t>(a) * K;
                for (int32_t c = 0; c < K; ++c) {
                    ysr[c] += qr * tr[c] - qi * ti[c];
                    ysi[c] += qr * ti[c] + qi * tr[c];
                }
            }
            const double cpsi = CosPsi_[i], spsi = SinPsi_[i];
            const double cth  = CosTheta_[i], sth = SinTheta_[i];
            const double inv_si = isq64_[i] * isq64_[i];
            const double* vi = V + static_cast<size_t>(i) * K;
            double* co = CV + static_cast<size_t>(i) * K;
            double* so = SV + static_cast<size_t>(i) * K;
            for (int32_t c = 0; c < K; ++c) {
                co[c] = (cpsi * ycr[c] - spsi * yci[c]) - inv_si * vi[c];
                so[c] = (sth * ysr[c] + cth * ysi[c]);
            }
        }
    }

    // KD-tree blocks for fast exact bounding-ball neighbor search when building CSR
    void build_kd_blocks() {
        perm_bg_ = bg_nodes_;
        blocks_.clear();
        if (perm_bg_.empty()) return;
        struct Range { int32_t l, r; };
        std::vector<Range> stack;
        stack.push_back({0, static_cast<int32_t>(perm_bg_.size())});
        while (!stack.empty()) {
            Range rg = stack.back();
            stack.pop_back();
            int32_t len = rg.r - rg.l;
            if (len <= 64) {
                Block blk;
                blk.start = rg.l;
                blk.end = rg.r;
                for (int32_t d = 0; d < Dp_; ++d) {
                    double mean = 0.0;
                    for (int32_t k = rg.l; k < rg.r; ++k) mean += P64_soa_[static_cast<size_t>(d) * N_ + perm_bg_[k]];
                    blk.center[d] = mean / static_cast<double>(len);
                }
                double mr2 = 0.0, ml = 0.0;
                for (int32_t k = rg.l; k < rg.r; ++k) {
                    int32_t idx = perm_bg_[k];
                    double r2 = 0.0;
                    for (int32_t d = 0; d < Dp_; ++d) {
                        double df = P64_soa_[static_cast<size_t>(d) * N_ + idx] - blk.center[d];
                        r2 += df * df;
                    }
                    if (r2 > mr2) mr2 = r2;
                    if (Length_[idx] > ml) ml = Length_[idx];
                }
                blk.radius = std::sqrt(mr2);
                blk.max_len = ml;
                blocks_.push_back(blk);
                continue;
            }
            int32_t best_d = 0;
            double best_sp = -1.0;
            for (int32_t d = 0; d < Dp_; ++d) {
                double mn = 1e300, mx = -1e300;
                for (int32_t k = rg.l; k < rg.r; ++k) {
                    double v = P64_soa_[static_cast<size_t>(d) * N_ + perm_bg_[k]];
                    if (v < mn) mn = v;
                    if (v > mx) mx = v;
                }
                if (mx - mn > best_sp) { best_sp = mx - mn; best_d = d; }
            }
            int32_t mid = rg.l + len / 2;
            const double* Pd = P64_soa_.data() + static_cast<size_t>(best_d) * N_;
            std::nth_element(perm_bg_.begin() + rg.l, perm_bg_.begin() + mid, perm_bg_.begin() + rg.r,
                             [Pd](int32_t a, int32_t b) { return Pd[a] < Pd[b]; });
            stack.push_back({mid, rg.r});
            stack.push_back({rg.l, mid});
        }
    }

    void clear_csr_hub() {
        std::vector<size_t>().swap(csr_ptr_);
        std::vector<int32_t>().swap(csr_col_);
        std::vector<float>().swap(csr_C32_);
        std::vector<float>().swap(csr_S32_);
        std::vector<double>().swap(csr_C64_);
        std::vector<double>().swap(csr_S64_);
        std::vector<double>().swap(hub_C_rows_);
        std::vector<double>().swap(hub_S_rows_);
        std::vector<double>().swap(hub_C_cols_);
        std::vector<float>().swap(hub_C_rows32_);
        std::vector<float>().swap(hub_S_rows32_);
        std::vector<float>().swap(hub_C_cols32_);
    }

    // Two-pass zero-double-buffer CSR + Hub builder (peak RAM = final CSR + Hub, NO temp row_cols/row_amps!)
    bool build_csr_hub(double lambda) {
        clear_csr_hub();
        const int32_t nb = static_cast<int32_t>(blocks_.size());
        const int32_t nh = static_cast<int32_t>(hub_nodes_.size());
        double entry_cut = high_cancel_ ? std::min(1e-5, 2.5e-3 * static_cast<double>(tol_))
                                        : std::min(2e-5, 1.5e-2 * static_cast<double>(tol_));
        if (high_cancel_ && static_cast<double>(tol_) <= 5e-4) {
            entry_cut = std::min(entry_cut, 1e-6);
        }
        double log_cut = -std::log(entry_cut);

        std::vector<std::vector<int32_t>> cand_blks(nb);
        std::vector<size_t> row_cnt(N_, 0);
        std::vector<double> deg(N_, 0.0);
        size_t nnz = 0;

        for (int pass_try = 0; pass_try < 2; ++pass_try) {
            for (int32_t a = 0; a < nb; ++a) {
                cand_blks[a].clear();
                const Block& ba = blocks_[a];
                for (int32_t b = 0; b < nb; ++b) {
                    const Block& bb = blocks_[b];
                    double d2 = 0.0;
                    for (int32_t d = 0; d < Dp_; ++d) {
                        double df = ba.center[d] - bb.center[d];
                        d2 += df * df;
                    }
                    double dmin = std::max(0.0, std::sqrt(d2) - ba.radius - bb.radius);
                    double denom = ba.max_len * ba.max_len + bb.max_len * bb.max_len;
                    if ((dmin * dmin) <= log_cut * denom) cand_blks[a].push_back(b);
                }
            }

            // Pass 1: count exact per-row nnz and accumulate exact degrees with ZERO temporary edge lists!
            std::fill(row_cnt.begin(), row_cnt.end(), 0);
            std::fill(deg.begin(), deg.end(), 0.0);

            #pragma omp parallel for schedule(dynamic, 1)
            for (int32_t bi = 0; bi < nb; ++bi) {
                const Block& ba = blocks_[bi];
                for (int32_t ki = ba.start; ki < ba.end; ++ki) {
                    const int32_t i = perm_bg_[ki];
                    double pi[32];
                    for (int32_t d = 0; d < Dp_; ++d) pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                    const double l2i = Length2_64_[i];
                    double dsum = 0.0;
                    size_t cnt = 0;
                    for (int32_t bj : cand_blks[bi]) {
                        const Block& bb = blocks_[bj];
                        for (int32_t kj = bb.start; kj < bb.end; ++kj) {
                            const int32_t j = perm_bg_[kj];
                            if (i == j) continue;
                            double d2 = 0.0, ud = 0.0;
                            for (int32_t d = 0; d < Dp_; ++d) {
                                double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                                d2 += df * df;
                                ud += u64_[d] * df;
                            }
                            const double arg = (d2 + lambda * ud * ud) / (l2i + Length2_64_[j]);
                            if (arg <= log_cut) {
                                dsum += std::exp(-arg);
                                ++cnt;
                            }
                        }
                    }
                    for (int32_t j : hub_nodes_) {
                        double d2 = 0.0, ud = 0.0;
                        for (int32_t d = 0; d < Dp_; ++d) {
                            double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                            d2 += df * df;
                            ud += u64_[d] * df;
                        }
                        dsum += std::exp(-(d2 + lambda * ud * ud) / (l2i + Length2_64_[j]));
                    }
                    row_cnt[i] = cnt;
                    deg[i] = dsum;
                }
            }
            #pragma omp parallel for schedule(static)
            for (int32_t hi = 0; hi < nh; ++hi) {
                const int32_t i = hub_nodes_[hi];
                double pi[32];
                for (int32_t d = 0; d < Dp_; ++d) pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                const double l2i = Length2_64_[i];
                double dsum = 0.0;
                for (int32_t j = 0; j < N_; ++j) {
                    if (i == j) continue;
                    double d2 = 0.0, ud = 0.0;
                    for (int32_t d = 0; d < Dp_; ++d) {
                        double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                        d2 += df * df;
                        ud += u64_[d] * df;
                    }
                    dsum += std::exp(-(d2 + lambda * ud * ud) / (l2i + Length2_64_[j]));
                }
                deg[i] = dsum;
            }

            csr_ptr_.assign(N_ + 1, 0);
            for (int32_t i = 0; i < N_; ++i) csr_ptr_[i + 1] = csr_ptr_[i] + row_cnt[i];
            nnz = csr_ptr_[N_];
            const bool use_fp64_csr = high_cancel_ && (static_cast<double>(tol_) < 1e-4);
            const uint64_t csr_bytes = static_cast<uint64_t>(nnz) * (use_fp64_csr ? 20ull : 12ull);
            const uint64_t hub_bytes = 3ull * static_cast<uint64_t>(nh) * static_cast<uint64_t>(N_) * (use_fp64_csr ? 8ull : 4ull);
            if (csr_bytes + hub_bytes <= 720ull * 1024 * 1024) break;
            if (pass_try == 0) {
                entry_cut *= 6.0;
                log_cut = -std::log(entry_cut);
                continue;
            }
            clear_csr_hub();
            return false;
        }

        isq64_.resize(N_);
        isq32_.resize(N_);
        cur_eta_ = 0.0;
        for (int32_t i = 0; i < N_; ++i) {
            double si = static_cast<double>(beta_) + deg[i];
            isq64_[i] = 1.0 / std::sqrt(si);
            isq32_[i] = static_cast<float>(isq64_[i]);
            cur_eta_ = std::max(cur_eta_, deg[i] / si);
        }

        const bool use_fp64_csr = high_cancel_ && (static_cast<double>(tol_) < 1e-4);
        csr_col_.resize(nnz);
        if (use_fp64_csr) {
            csr_C64_.resize(nnz); csr_S64_.resize(nnz);
        } else {
            csr_C32_.resize(nnz); csr_S32_.resize(nnz);
        }

        // Pass 2: fill CSR entries directly in place (zero extra heap allocations!)
        #pragma omp parallel for schedule(dynamic, 1)
        for (int32_t bi = 0; bi < nb; ++bi) {
            const Block& ba = blocks_[bi];
            for (int32_t ki = ba.start; ki < ba.end; ++ki) {
                const int32_t i = perm_bg_[ki];
                if (row_cnt[i] == 0) continue;
                size_t pos = csr_ptr_[i];
                const size_t end_pos = csr_ptr_[i + 1];
                double pi[32], omi[32];
                for (int32_t d = 0; d < Dp_; ++d) {
                    pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                    omi[d] = Om64_soa_[static_cast<size_t>(d) * N_ + i];
                }
                const double phi = Phi64_[i], l2i = Length2_64_[i], isqi = isq64_[i];
                for (int32_t bj : cand_blks[bi]) {
                    const Block& bb = blocks_[bj];
                    for (int32_t kj = bb.start; kj < bb.end; ++kj) {
                        const int32_t j = perm_bg_[kj];
                        if (i == j) continue;
                        double d2 = 0.0, ud = 0.0;
                        for (int32_t d = 0; d < Dp_; ++d) {
                            double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                            d2 += df * df;
                            ud += u64_[d] * df;
                        }
                        const double arg = (d2 + lambda * ud * ud) / (l2i + Length2_64_[j]);
                        if (arg <= log_cut && pos < end_pos) {
                            double wc = 0.0, ws = 0.0;
                            for (int32_t d = 0; d < Dp_; ++d) {
                                double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                                wc += omi[d] * df;
                                ws += (omi[d] + Om64_soa_[static_cast<size_t>(d) * N_ + j]) * df;
                            }
                            double amp = std::exp(-arg) * isqi * isq64_[j];
                            double dph = phi - Phi64_[j];
                            double cv = amp * std::cos(wc + dph);
                            double sv = amp * std::sin(0.5 * ws + dph);
                            csr_col_[pos] = j;
                            if (use_fp64_csr) { csr_C64_[pos] = cv; csr_S64_[pos] = sv; }
                            else { csr_C32_[pos] = static_cast<float>(cv); csr_S32_[pos] = static_cast<float>(sv); }
                            ++pos;
                        }
                    }
                }
            }
        }

        rebuild_hub_matrices(lambda);
        return true;
    }

    void rebuild_hub_matrices(double lambda) {
        const int32_t nh = static_cast<int32_t>(hub_nodes_.size());
        const bool use_fp64_csr = high_cancel_ && (static_cast<double>(tol_) < 1e-4);
        if (use_fp64_csr) {
            hub_C_rows_.resize(static_cast<size_t>(nh) * N_);
            hub_S_rows_.resize(static_cast<size_t>(nh) * N_);
            hub_C_cols_.resize(static_cast<size_t>(N_) * nh);
        } else {
            hub_C_rows32_.resize(static_cast<size_t>(nh) * N_);
            hub_S_rows32_.resize(static_cast<size_t>(nh) * N_);
            hub_C_cols32_.resize(static_cast<size_t>(N_) * nh);
        }
        #pragma omp parallel for schedule(static)
        for (int32_t hi = 0; hi < nh; ++hi) {
            const int32_t h = hub_nodes_[hi];
            double ph[32], omh[32];
            for (int32_t d = 0; d < Dp_; ++d) {
                ph[d] = P64_soa_[static_cast<size_t>(d) * N_ + h];
                omh[d] = Om64_soa_[static_cast<size_t>(d) * N_ + h];
            }
            const double phih = Phi64_[h], l2h = Length2_64_[h], isqh = isq64_[h];
            for (int32_t j = 0; j < N_; ++j) {
                double cv_hj = 0.0, sv_hj = 0.0, cv_jh = 0.0;
                if (h != j) {
                    double d2 = 0.0, ud = 0.0, wc_hj = 0.0, wc_jh = 0.0, ws_hj = 0.0;
                    for (int32_t d = 0; d < Dp_; ++d) {
                        double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - ph[d];
                        double omj = Om64_soa_[static_cast<size_t>(d) * N_ + j];
                        d2 += df * df; ud += u64_[d] * df;
                        wc_hj += omh[d] * df; wc_jh -= omj * df; ws_hj += (omh[d] + omj) * df;
                    }
                    double amp = std::exp(-(d2 + lambda * ud * ud) / (l2h + Length2_64_[j])) * isqh * isq64_[j];
                    double dph = phih - Phi64_[j];
                    cv_hj = amp * std::cos(wc_hj + dph);
                    sv_hj = amp * std::sin(0.5 * ws_hj + dph);
                    cv_jh = amp * std::cos(wc_jh - dph);
                }
                if (use_fp64_csr) {
                    hub_C_rows_[static_cast<size_t>(hi) * N_ + j] = cv_hj;
                    hub_S_rows_[static_cast<size_t>(hi) * N_ + j] = sv_hj;
                    hub_C_cols_[static_cast<size_t>(j) * nh + hi] = cv_jh;
                } else {
                    hub_C_rows32_[static_cast<size_t>(hi) * N_ + j] = static_cast<float>(cv_hj);
                    hub_S_rows32_[static_cast<size_t>(hi) * N_ + j] = static_cast<float>(sv_hj);
                    hub_C_cols32_[static_cast<size_t>(j) * nh + hi] = static_cast<float>(cv_jh);
                }
            }
        }
    }

    void build_dense_cache(double lambda) {
        compute_dense_degrees(lambda);
        const int32_t n = N_, dp = Dp_;
        const float lam_f = static_cast<float>(lambda);
        dense_C32_.resize(static_cast<size_t>(n) * n);
        dense_S32_.resize(static_cast<size_t>(n) * n);
        const float* P = P_soa_.data();
        const float* Om = Om_soa_.data();
        const float* Ph = Phi_.data();
        const float* L2 = Length2_.data();
        const float* uv = u32_.data();
        const float* isqp = isq32_.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            float pi[32], omi[32];
            for (int32_t d = 0; d < dp; ++d) {
                pi[d] = P[static_cast<size_t>(d) * n + i];
                omi[d] = Om[static_cast<size_t>(d) * n + i];
            }
            const float phi = Ph[i], l2i = L2[i], isqi = isqp[i];
            float* cd = dense_C32_.data() + static_cast<size_t>(i) * n;
            float* sd = dense_S32_.data() + static_cast<size_t>(i) * n;
            int32_t j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            const __m256 vlam = _mm256_set1_ps(lam_f);
            const __m256 vl2i = _mm256_set1_ps(l2i);
            const __m256 vphi = _mm256_set1_ps(phi);
            const __m256 visqi = _mm256_set1_ps(isqi);
            const __m256 vhalf = _mm256_set1_ps(0.5f);
            const __m256 vzero = _mm256_setzero_ps();
            for (; j + 8 <= n; j += 8) {
                __m256 d2 = vzero, ud = vzero, wc = vzero, ws = vzero;
                for (int32_t d = 0; d < dp; ++d) {
                    const float* pc = P + static_cast<size_t>(d) * n + j;
                    const float* oc = Om + static_cast<size_t>(d) * n + j;
                    __m256 df = _mm256_sub_ps(_mm256_loadu_ps(pc), _mm256_set1_ps(pi[d]));
                    d2 = _mm256_fmadd_ps(df, df, d2);
                    ud = _mm256_fmadd_ps(_mm256_set1_ps(uv[d]), df, ud);
                    __m256 vomi = _mm256_set1_ps(omi[d]);
                    wc = _mm256_fmadd_ps(vomi, df, wc);
                    ws = _mm256_fmadd_ps(_mm256_add_ps(vomi, _mm256_loadu_ps(oc)), df, ws);
                }
                __m256 arg = _mm256_sub_ps(
                    vzero,
                    _mm256_div_ps(_mm256_fmadd_ps(vlam, _mm256_mul_ps(ud, ud), d2),
                                  _mm256_add_ps(vl2i, _mm256_loadu_ps(L2 + j))));
                __m256 amp = _mm256_mul_ps(avx2_exp_neg_ps(arg),
                                           _mm256_mul_ps(visqi, _mm256_loadu_ps(isqp + j)));
                __m256 dph = _mm256_sub_ps(vphi, _mm256_loadu_ps(Ph + j));
                __m256 sd1, cv, sv, cd1;
                avx2_sincos_ps(_mm256_add_ps(wc, dph), sd1, cv);
                avx2_sincos_ps(_mm256_fmadd_ps(vhalf, ws, dph), sv, cd1);
                _mm256_storeu_ps(cd + j, _mm256_mul_ps(amp, cv));
                _mm256_storeu_ps(sd + j, _mm256_mul_ps(amp, sv));
            }
#endif
            for (; j < n; ++j) {
                float d2 = 0.0f, ud = 0.0f, wc = 0.0f, ws = 0.0f;
                for (int32_t d = 0; d < dp; ++d) {
                    float df = P[static_cast<size_t>(d) * n + j] - pi[d];
                    d2 += df * df; ud += uv[d] * df;
                    wc += omi[d] * df; ws += (omi[d] + Om[static_cast<size_t>(d) * n + j]) * df;
                }
                float amp = simd_exp_neg_f32(-(d2 + lam_f * ud * ud) / (l2i + L2[j])) * isqi * isqp[j];
                float dph = phi - Ph[j];
                float s_tmp, c_val, s_val, c_tmp;
                simd_sincos_f32(wc + dph, s_tmp, c_val);
                simd_sincos_f32(0.5f * ws + dph, s_val, c_tmp);
                cd[j] = amp * c_val;
                sd[j] = amp * s_val;
            }
            cd[i] = 0.0f;
            sd[i] = 0.0f;
        }
    }

    void compute_dense_degrees(double lambda) {
        isq64_.resize(N_);
        isq32_.resize(N_);
        const int32_t n = N_, dp = Dp_;
        const float lam_f = static_cast<float>(lambda);
        const float* P = P_soa_.data();
        const float* L2 = Length2_.data();
        const float* uv = u32_.data();
        double eta = 0.0;
        #pragma omp parallel for schedule(static) reduction(max:eta)
        for (int32_t i = 0; i < n; ++i) {
            float pi[32];
            for (int32_t d = 0; d < dp; ++d) pi[d] = P[static_cast<size_t>(d) * n + i];
            const float l2i = L2[i];
            double dsum = -1.0; // subtract self term j==i (exp(0)=1)
            int32_t j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            const __m256 vlam = _mm256_set1_ps(lam_f);
            const __m256 vl2i = _mm256_set1_ps(l2i);
            const __m256 vzero = _mm256_setzero_ps();
            __m256 vacc = vzero;
            for (; j + 8 <= n; j += 8) {
                __m256 d2 = vzero, ud = vzero;
                for (int32_t d = 0; d < dp; ++d) {
                    __m256 df = _mm256_sub_ps(_mm256_loadu_ps(P + static_cast<size_t>(d) * n + j), _mm256_set1_ps(pi[d]));
                    d2 = _mm256_fmadd_ps(df, df, d2);
                    ud = _mm256_fmadd_ps(_mm256_set1_ps(uv[d]), df, ud);
                }
                __m256 arg = _mm256_sub_ps(
                    vzero,
                    _mm256_div_ps(_mm256_fmadd_ps(vlam, _mm256_mul_ps(ud, ud), d2),
                                  _mm256_add_ps(vl2i, _mm256_loadu_ps(L2 + j))));
                vacc = _mm256_add_ps(vacc, avx2_exp_neg_ps(arg));
            }
            alignas(32) float abuf[8];
            _mm256_store_ps(abuf, vacc);
            for (int lane = 0; lane < 8; ++lane) dsum += static_cast<double>(abuf[lane]);
#endif
            for (; j < n; ++j) {
                float d2 = 0.0f, ud = 0.0f;
                for (int32_t d = 0; d < dp; ++d) {
                    float df = P[static_cast<size_t>(d) * n + j] - pi[d];
                    d2 += df * df; ud += uv[d] * df;
                }
                dsum += static_cast<double>(simd_exp_neg_f32(-(d2 + lam_f * ud * ud) / (l2i + L2[j])));
            }
            if (dsum < 0.0) dsum = 0.0;
            double si = static_cast<double>(beta_) + dsum;
            isq64_[i] = 1.0 / std::sqrt(si);
            isq32_[i] = static_cast<float>(isq64_[i]);
            eta = std::max(eta, dsum / si);
        }
        cur_eta_ = eta;
    }

    void build_operator_for_lambda(double lambda) {
        if (mode_ == MODE_DEMOD_QR) {
            bool ok = build_demod_qr(lambda);
            // On the very first nonzero lambda (e.g., open-loop stretch / closed-loop), verify accuracy!
            if (ok && lambda > 0.0 && !qr_checked_stretch_) {
                qr_checked_stretch_ = true;
                std::vector<int32_t> chk;
                const int32_t ns = static_cast<int32_t>(sample_rows_.size());
                const int32_t nc_chk = std::min<int32_t>(16, ns);
                for (int32_t k = 0; k < nc_chk; ++k) chk.push_back(sample_rows_[(k * ns) / nc_chk]);
                double ec = 1e9, es = 1e9;
                check_current_qr_accuracy(lambda, chk, ec, es);
                const double s_weight = std::max(1.0, 0.30 * static_cast<double>(sigma_));
                if (std::max(ec, es * s_weight) > 0.45 * static_cast<double>(tol_)) {
                    // Try bumping rank once before falling back
                    int32_t new_r = std::min<int32_t>(360, static_cast<int32_t>(col_lm_.size()) + 96);
                    int32_t new_s = std::min<int32_t>(N_, new_r + std::max<int32_t>(32, new_r / 3));
                    select_landmarks_qr(new_r, new_s);
                    ok = test_demod_qr_accuracy(lambda, chk, ec, es) &&
                         (std::max(ec, es * s_weight) <= 0.45 * static_cast<double>(tol_));
                }
            }
            if (!ok) {
                clear_demod_qr();
                const uint64_t dense_bytes = 2ull * static_cast<uint64_t>(N_) * N_ * sizeof(float);
                if (!high_cancel_ && dense_bytes <= 384ull * 1024 * 1024) {
                    mode_ = MODE_DENSE_CACHE;
                    build_dense_cache(lambda);
                } else {
                    mode_ = MODE_DENSE_MF;
                    compute_dense_degrees(lambda);
                }
            }
        } else if (mode_ == MODE_CSR_HUB) {
            if (!build_csr_hub(lambda)) {
                mode_ = MODE_DENSE_MF;
                compute_dense_degrees(lambda);
            }
        } else if (mode_ == MODE_DENSE_CACHE) {
            build_dense_cache(lambda);
        } else {
            compute_dense_degrees(lambda);
        }
        op_lambda_ = lambda;
        op_valid_ = true;
    }

    void ensure_operator_lambda(double lambda) {
        if (!op_valid_ || op_lambda_ != lambda) build_operator_for_lambda(lambda);
    }

    void apply_patch_update(const fmm_q::PatchView& patch) {
        bool geom_changed = false;
        std::vector<int32_t> patched_nodes(patch.count);
        for (int32_t k = 0; k < patch.count; ++k) {
            const int32_t idx = patch.node[k];
            patched_nodes[k] = idx;
            for (int32_t d = 0; d < Dp_; ++d) {
                float np = patch.P[static_cast<size_t>(k) * Dp_ + d];
                if (np != P_soa_[static_cast<size_t>(d) * N_ + idx]) geom_changed = true;
                P_soa_[static_cast<size_t>(d) * N_ + idx] = np;
                P64_soa_[static_cast<size_t>(d) * N_ + idx] = static_cast<double>(np);
                double pt_new = static_cast<double>(np) - p_mean_[d];
                Pt64_soa_[static_cast<size_t>(d) * N_ + idx] = pt_new;
                Pt_soa_[static_cast<size_t>(d) * N_ + idx] = static_cast<float>(pt_new);
                float no = patch.Omega[static_cast<size_t>(k) * Dp_ + d];
                Om_soa_[static_cast<size_t>(d) * N_ + idx] = no;
                Om64_soa_[static_cast<size_t>(d) * N_ + idx] = static_cast<double>(no);
            }
            Phi_[idx] = patch.Phi[k];
            Phi64_[idx] = static_cast<double>(patch.Phi[k]);
            update_node_phases(idx);
            if (patch.Length[k] != Length_[idx]) geom_changed = true;
            Length_[idx] = patch.Length[k];
            double lv = static_cast<double>(patch.Length[k]);
            Length2_64_[idx] = lv * lv;
            Length2_[idx] = static_cast<float>(Length2_64_[idx]);
        }

        // Incremental §7.1 update for CSR + Hub when only Phi/Omega changed (R6 & any pure phase/omega patch!)
        if (mode_ == MODE_CSR_HUB && op_valid_ && !geom_changed) {
            std::vector<uint8_t> dirty(N_, 0);
            for (int32_t idx : patched_nodes) dirty[idx] = 1;
            const double lam = op_lambda_;
            #pragma omp parallel for schedule(dynamic, 32)
            for (int32_t i = 0; i < N_; ++i) {
                const size_t s = csr_ptr_[i], e = csr_ptr_[i + 1];
                if (s == e) continue;
                bool di = dirty[i] != 0;
                double pi[32], omi[32];
                for (int32_t d = 0; d < Dp_; ++d) {
                    pi[d] = P64_soa_[static_cast<size_t>(d) * N_ + i];
                    omi[d] = Om64_soa_[static_cast<size_t>(d) * N_ + i];
                }
                const double phi = Phi64_[i], l2i = Length2_64_[i], isqi = isq64_[i];
                for (size_t idx = s; idx < e; ++idx) {
                    const int32_t j = csr_col_[idx];
                    if (!di && !dirty[j]) continue;
                    double d2 = 0.0, ud = 0.0, wc = 0.0, ws = 0.0;
                    for (int32_t d = 0; d < Dp_; ++d) {
                        double df = P64_soa_[static_cast<size_t>(d) * N_ + j] - pi[d];
                        d2 += df * df; ud += u64_[d] * df;
                        wc += omi[d] * df; ws += (omi[d] + Om64_soa_[static_cast<size_t>(d) * N_ + j]) * df;
                    }
                    double amp = std::exp(-(d2 + lam * ud * ud) / (l2i + Length2_64_[j])) * isqi * isq64_[j];
                    double dph = phi - Phi64_[j];
                    double cv = amp * std::cos(wc + dph);
                    double sv = amp * std::sin(0.5 * ws + dph);
                    if (!csr_C64_.empty()) { csr_C64_[idx] = cv; csr_S64_[idx] = sv; }
                    else { csr_C32_[idx] = static_cast<float>(cv); csr_S32_[idx] = static_cast<float>(sv); }
                }
            }
            if (!hub_nodes_.empty()) {
                rebuild_hub_matrices(lam);
            }
            return;
        }

        if (mode_ == MODE_CSR_HUB && geom_changed) {
            for (int32_t idx : patched_nodes) {
                if (!is_hub_[idx]) { is_hub_[idx] = 1; hub_nodes_.push_back(idx); }
            }
            bg_nodes_.clear();
            for (int32_t i = 0; i < N_; ++i) if (!is_hub_[i]) bg_nodes_.push_back(i);
            build_kd_blocks();
            op_valid_ = false;
            return;
        }

        if (mode_ == MODE_DEMOD_QR) {
            // Insert ALL patched nodes (up to budget) into BOTH col_lm_ and row_lm_ so patched columns & rows
            // are captured exactly in the QR span, then sanity-check accuracy!
            std::vector<uint8_t> in_col(N_, 0), in_row(N_, 0);
            for (int32_t l : col_lm_) in_col[l] = 1;
            for (int32_t l : row_lm_) in_row[l] = 1;
            for (int32_t idx : patched_nodes) {
                if (!in_col[idx] && static_cast<int32_t>(col_lm_.size()) < 288) {
                    col_lm_.push_back(idx);
                    in_col[idx] = 1;
                }
                if (!in_row[idx] && static_cast<int32_t>(row_lm_.size()) < 416) {
                    row_lm_.push_back(idx);
                    in_row[idx] = 1;
                }
            }
            const int32_t r_now = static_cast<int32_t>(col_lm_.size());
            const int32_t target_s = std::min<int32_t>(N_, r_now + std::max<int32_t>(32, r_now / 3));
            for (int32_t i = 0; i < N_ && static_cast<int32_t>(row_lm_.size()) < target_s; i += std::max<int32_t>(1, N_ / 257)) {
                if (!in_row[i]) { row_lm_.push_back(i); in_row[i] = 1; }
            }
            // Quick accuracy check on patched + background rows; fall back cleanly if geometry broke low-rank!
            std::vector<int32_t> check_rows;
            const int32_t p_take = std::min<int32_t>(8, static_cast<int32_t>(patched_nodes.size()));
            for (int32_t k = 0; k < p_take; ++k) {
                check_rows.push_back(patched_nodes[(k * patched_nodes.size()) / p_take]);
            }
            const int32_t ns = static_cast<int32_t>(sample_rows_.size());
            const int32_t b_take = std::min<int32_t>(8, ns);
            for (int32_t k = 0; k < b_take; ++k) {
                check_rows.push_back(sample_rows_[(k * ns) / b_take]);
            }
            double ec = 1e9, es = 1e9;
            const double s_weight = std::max(1.0, 0.30 * static_cast<double>(sigma_));
            if (test_demod_qr_accuracy(op_lambda_, check_rows, ec, es) &&
                std::max(ec, es * s_weight) <= 0.40 * static_cast<double>(tol_)) {
                op_valid_ = true;
            } else {
                clear_demod_qr();
                const uint64_t dense_bytes = 2ull * static_cast<uint64_t>(N_) * N_ * sizeof(float);
                mode_ = (!high_cancel_ && dense_bytes <= 384ull * 1024 * 1024) ? MODE_DENSE_CACHE : MODE_DENSE_MF;
                op_valid_ = false;
            }
            return;
        }

        op_valid_ = false;
    }

    void matvec_CS(double lambda, const double* V, double* CV, double* SV) const {
        const int32_t n = N_, c_dim = C_;
        if (mode_ == MODE_DEMOD_QR) {
            matvec_demod_qr_K(V, CV, SV, c_dim);
            return;
        }

        if (mode_ == MODE_CSR_HUB) {
            const int32_t nh = static_cast<int32_t>(hub_nodes_.size());
            const bool use_fp64_csr = !csr_C64_.empty();
            const bool use_fp64_hub = !hub_C_rows_.empty();
            #pragma omp parallel for schedule(dynamic, 32)
            for (int32_t i = 0; i < n; ++i) {
                double* co = CV + static_cast<size_t>(i) * c_dim;
                double* so = SV + static_cast<size_t>(i) * c_dim;
                std::fill(co, co + c_dim, 0.0);
                std::fill(so, so + c_dim, 0.0);
                if (is_hub_[i]) continue;
                const size_t s = csr_ptr_[i], e = csr_ptr_[i + 1];
                if (use_fp64_csr) {
                    for (size_t idx = s; idx < e; ++idx) {
                        const double cv = csr_C64_[idx], sv = csr_S64_[idx];
                        const double* vj = V + static_cast<size_t>(csr_col_[idx]) * c_dim;
                        for (int32_t c = 0; c < c_dim; ++c) { co[c] += cv * vj[c]; so[c] += sv * vj[c]; }
                    }
                } else {
                    for (size_t idx = s; idx < e; ++idx) {
                        const double cv = static_cast<double>(csr_C32_[idx]);
                        const double sv = static_cast<double>(csr_S32_[idx]);
                        const double* vj = V + static_cast<size_t>(csr_col_[idx]) * c_dim;
                        for (int32_t c = 0; c < c_dim; ++c) { co[c] += cv * vj[c]; so[c] += sv * vj[c]; }
                    }
                }
                for (int32_t hi = 0; hi < nh; ++hi) {
                    const int32_t h = hub_nodes_[hi];
                    const double cv = use_fp64_hub
                        ? hub_C_cols_[static_cast<size_t>(i) * nh + hi]
                        : static_cast<double>(hub_C_cols32_[static_cast<size_t>(i) * nh + hi]);
                    const double sv = use_fp64_hub
                        ? -hub_S_rows_[static_cast<size_t>(hi) * n + i]
                        : -static_cast<double>(hub_S_rows32_[static_cast<size_t>(hi) * n + i]);
                    const double* vh = V + static_cast<size_t>(h) * c_dim;
                    for (int32_t c = 0; c < c_dim; ++c) { co[c] += cv * vh[c]; so[c] += sv * vh[c]; }
                }
            }
            #pragma omp parallel for schedule(static)
            for (int32_t hi = 0; hi < nh; ++hi) {
                const int32_t h = hub_nodes_[hi];
                double* co = CV + static_cast<size_t>(h) * c_dim;
                double* so = SV + static_cast<size_t>(h) * c_dim;
                if (use_fp64_hub) {
                    const double* cr = hub_C_rows_.data() + static_cast<size_t>(hi) * n;
                    const double* sr = hub_S_rows_.data() + static_cast<size_t>(hi) * n;
                    for (int32_t j = 0; j < n; ++j) {
                        const double cv = cr[j], sv = sr[j];
                        const double* vj = V + static_cast<size_t>(j) * c_dim;
                        for (int32_t c = 0; c < c_dim; ++c) { co[c] += cv * vj[c]; so[c] += sv * vj[c]; }
                    }
                } else {
                    const float* cr = hub_C_rows32_.data() + static_cast<size_t>(hi) * n;
                    const float* sr = hub_S_rows32_.data() + static_cast<size_t>(hi) * n;
                    for (int32_t j = 0; j < n; ++j) {
                        const double cv = static_cast<double>(cr[j]), sv = static_cast<double>(sr[j]);
                        const double* vj = V + static_cast<size_t>(j) * c_dim;
                        for (int32_t c = 0; c < c_dim; ++c) { co[c] += cv * vj[c]; so[c] += sv * vj[c]; }
                    }
                }
            }
            return;
        }

        if (mode_ == MODE_DENSE_CACHE) {
            std::vector<float> V32(static_cast<size_t>(n) * c_dim);
            for (size_t i = 0; i < V32.size(); ++i) V32[i] = static_cast<float>(V[i]);
            static constexpr int32_t BI = 4;
            #pragma omp parallel for schedule(static)
            for (int32_t i0 = 0; i0 < n; i0 += BI) {
                const int32_t bi_len = std::min(BI, n - i0);
                const float* cr[BI];
                const float* sr[BI];
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    cr[bi] = dense_C32_.data() + static_cast<size_t>(i0 + bi) * n;
                    sr[bi] = dense_S32_.data() + static_cast<size_t>(i0 + bi) * n;
                }
                alignas(32) float ac[BI][64] = {{0}}, as[BI][64] = {{0}};
                for (int32_t j = 0; j < n; ++j) {
                    const float* vj = V32.data() + static_cast<size_t>(j) * c_dim;
                    for (int32_t bi = 0; bi < bi_len; ++bi) {
                        const float cv = cr[bi][j], sv = sr[bi][j];
                        float* acp = ac[bi];
                        float* asp = as[bi];
                        for (int32_t c = 0; c < c_dim; ++c) {
                            acp[c] += cv * vj[c];
                            asp[c] += sv * vj[c];
                        }
                    }
                }
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    double* co = CV + static_cast<size_t>(i0 + bi) * c_dim;
                    double* so = SV + static_cast<size_t>(i0 + bi) * c_dim;
                    for (int32_t c = 0; c < c_dim; ++c) {
                        co[c] = static_cast<double>(ac[bi][c]);
                        so[c] = static_cast<double>(as[bi][c]);
                    }
                }
            }
            return;
        }

        // MODE_DENSE_MF: zero-contention AVX-512 / AVX2 4x64 tiled FP32 kernel + reused V32 tile GEMM!
        static constexpr int32_t BI = 4;
        static constexpr int32_t BJ = 64;
        const int32_t dp = Dp_;
        const float lam_f = static_cast<float>(lambda);
        const float* P = P_soa_.data();
        const float* Om = Om_soa_.data();
        const float* Ph = Phi_.data();
        const float* L2 = Length2_.data();
        const float* uv = u32_.data();
        const float* isqp = isq32_.data();
        std::vector<float> V32(static_cast<size_t>(n) * c_dim);
        for (size_t i = 0; i < V32.size(); ++i) V32[i] = static_cast<float>(V[i]);

        #pragma omp parallel for schedule(static)
        for (int32_t i0 = 0; i0 < n; i0 += BI) {
            const int32_t bi_len = std::min(BI, n - i0);
            float pi[BI][32], omi[BI][32];
            float phi[BI], l2i[BI], isqi[BI];
            for (int32_t bi = 0; bi < bi_len; ++bi) {
                const int32_t i = i0 + bi;
                for (int32_t d = 0; d < dp; ++d) {
                    pi[bi][d] = P[static_cast<size_t>(d) * n + i];
                    omi[bi][d] = Om[static_cast<size_t>(d) * n + i];
                }
                phi[bi] = Ph[i]; l2i[bi] = L2[i]; isqi[bi] = isqp[i];
            }
            alignas(64) float ac[BI][64] = {{0}}, as[BI][64] = {{0}};
            alignas(64) float cr[BI][BJ], sr[BI][BJ];

            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                const int32_t j1 = std::min(j0 + BJ, n);
                const int32_t bl = j1 - j0;
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    const int32_t i = i0 + bi;
                    int32_t bj = 0;
#if defined(__AVX512F__) && defined(__AVX512DQ__)
                    const __m512 vlam = _mm512_set1_ps(lam_f);
                    const __m512 vl2i = _mm512_set1_ps(l2i[bi]);
                    const __m512 vphi = _mm512_set1_ps(phi[bi]);
                    const __m512 visqi = _mm512_set1_ps(isqi[bi]);
                    const __m512 vhalf = _mm512_set1_ps(0.5f);
                    const __m512 vzero = _mm512_setzero_ps();
                    const __m512 vneg30 = _mm512_set1_ps(-30.0f);
                    for (; bj + 16 <= bl; bj += 16) {
                        const int32_t j = j0 + bj;
                        __m512 d2 = vzero, ud = vzero, wc = vzero, ws = vzero;
                        for (int32_t d = 0; d < dp; ++d) {
                            const float* pc = P + static_cast<size_t>(d) * n + j;
                            const float* oc = Om + static_cast<size_t>(d) * n + j;
                            __m512 df = _mm512_sub_ps(_mm512_loadu_ps(pc), _mm512_set1_ps(pi[bi][d]));
                            d2 = _mm512_fmadd_ps(df, df, d2);
                            ud = _mm512_fmadd_ps(_mm512_set1_ps(uv[d]), df, ud);
                            __m512 vomi = _mm512_set1_ps(omi[bi][d]);
                            wc = _mm512_fmadd_ps(vomi, df, wc);
                            ws = _mm512_fmadd_ps(_mm512_add_ps(vomi, _mm512_loadu_ps(oc)), df, ws);
                        }
                        __m512 arg = _mm512_sub_ps(
                            vzero,
                            _mm512_div_ps(_mm512_fmadd_ps(vlam, _mm512_mul_ps(ud, ud), d2),
                                          _mm512_add_ps(vl2i, _mm512_loadu_ps(L2 + j))));
                        if (_mm512_cmp_ps_mask(arg, vneg30, _CMP_LT_OQ) == 0xFFFF) {
                            _mm512_store_ps(cr[bi] + bj, vzero);
                            _mm512_store_ps(sr[bi] + bj, vzero);
                            continue;
                        }
                        __m512 amp = _mm512_mul_ps(avx512_exp_neg_ps(arg),
                                                   _mm512_mul_ps(visqi, _mm512_loadu_ps(isqp + j)));
                        __m512 dph = _mm512_sub_ps(vphi, _mm512_loadu_ps(Ph + j));
                        __m512 sd1, cv, sv, cd1;
                        avx512_sincos_ps(_mm512_add_ps(wc, dph), sd1, cv);
                        avx512_sincos_ps(_mm512_fmadd_ps(vhalf, ws, dph), sv, cd1);
                        _mm512_store_ps(cr[bi] + bj, _mm512_mul_ps(amp, cv));
                        _mm512_store_ps(sr[bi] + bj, _mm512_mul_ps(amp, sv));
                    }
#elif defined(__AVX2__) && defined(__FMA__)
                    const __m256 vlam = _mm256_set1_ps(lam_f);
                    const __m256 vl2i = _mm256_set1_ps(l2i[bi]);
                    const __m256 vphi = _mm256_set1_ps(phi[bi]);
                    const __m256 visqi = _mm256_set1_ps(isqi[bi]);
                    const __m256 vhalf = _mm256_set1_ps(0.5f);
                    const __m256 vzero = _mm256_setzero_ps();
                    for (; bj + 8 <= bl; bj += 8) {
                        const int32_t j = j0 + bj;
                        __m256 d2 = vzero, ud = vzero, wc = vzero, ws = vzero;
                        for (int32_t d = 0; d < dp; ++d) {
                            const float* pc = P + static_cast<size_t>(d) * n + j;
                            const float* oc = Om + static_cast<size_t>(d) * n + j;
                            __m256 df = _mm256_sub_ps(_mm256_loadu_ps(pc), _mm256_set1_ps(pi[bi][d]));
                            d2 = _mm256_fmadd_ps(df, df, d2);
                            ud = _mm256_fmadd_ps(_mm256_set1_ps(uv[d]), df, ud);
                            __m256 vomi = _mm256_set1_ps(omi[bi][d]);
                            wc = _mm256_fmadd_ps(vomi, df, wc);
                            ws = _mm256_fmadd_ps(_mm256_add_ps(vomi, _mm256_loadu_ps(oc)), df, ws);
                        }
                        __m256 arg = _mm256_sub_ps(
                            vzero,
                            _mm256_div_ps(_mm256_fmadd_ps(vlam, _mm256_mul_ps(ud, ud), d2),
                                          _mm256_add_ps(vl2i, _mm256_loadu_ps(L2 + j))));
                        __m256 amp = _mm256_mul_ps(avx2_exp_neg_ps(arg),
                                                   _mm256_mul_ps(visqi, _mm256_loadu_ps(isqp + j)));
                        __m256 dph = _mm256_sub_ps(vphi, _mm256_loadu_ps(Ph + j));
                        __m256 sd1, cv, sv, cd1;
                        avx2_sincos_ps(_mm256_add_ps(wc, dph), sd1, cv);
                        avx2_sincos_ps(_mm256_fmadd_ps(vhalf, ws, dph), sv, cd1);
                        _mm256_store_ps(cr[bi] + bj, _mm256_mul_ps(amp, cv));
                        _mm256_store_ps(sr[bi] + bj, _mm256_mul_ps(amp, sv));
                    }
#endif
                    for (; bj < bl; ++bj) {
                        const int32_t j = j0 + bj;
                        float d2 = 0.0f, ud = 0.0f, wc = 0.0f, ws = 0.0f;
                        for (int32_t d = 0; d < dp; ++d) {
                            float df = P[static_cast<size_t>(d) * n + j] - pi[bi][d];
                            d2 += df * df; ud += uv[d] * df;
                            wc += omi[bi][d] * df; ws += (omi[bi][d] + Om[static_cast<size_t>(d) * n + j]) * df;
                        }
                        float amp = simd_exp_neg_f32(-(d2 + lam_f * ud * ud) / (l2i[bi] + L2[j])) * isqi[bi] * isqp[j];
                        float dph = phi[bi] - Ph[j];
                        float s_d, c_v, s_v, c_d;
                        simd_sincos_f32(wc + dph, s_d, c_v);
                        simd_sincos_f32(0.5f * ws + dph, s_v, c_d);
                        cr[bi][bj] = amp * c_v;
                        sr[bi][bj] = amp * s_v;
                    }
                    if (i >= j0 && i < j1) { cr[bi][i - j0] = 0.0f; sr[bi][i - j0] = 0.0f; }
                }

                // Reuse V32[j0+bj] across all BI rows simultaneously with AVX-512 C-channel accumulation!
#if defined(__AVX512F__)
                for (int32_t c0 = 0; c0 < c_dim; c0 += 16) {
                    if (c0 + 16 <= c_dim) {
                        __m512 vac[BI], vas[BI];
                        for (int32_t bi = 0; bi < bi_len; ++bi) {
                            vac[bi] = _mm512_load_ps(ac[bi] + c0);
                            vas[bi] = _mm512_load_ps(as[bi] + c0);
                        }
                        for (int32_t bj = 0; bj < bl; ++bj) {
                            __m512 vv = _mm512_loadu_ps(V32.data() + static_cast<size_t>(j0 + bj) * c_dim + c0);
                            for (int32_t bi = 0; bi < bi_len; ++bi) {
                                vac[bi] = _mm512_fmadd_ps(_mm512_set1_ps(cr[bi][bj]), vv, vac[bi]);
                                vas[bi] = _mm512_fmadd_ps(_mm512_set1_ps(sr[bi][bj]), vv, vas[bi]);
                            }
                        }
                        for (int32_t bi = 0; bi < bi_len; ++bi) {
                            _mm512_store_ps(ac[bi] + c0, vac[bi]);
                            _mm512_store_ps(as[bi] + c0, vas[bi]);
                        }
                    } else {
                        for (int32_t bj = 0; bj < bl; ++bj) {
                            const float* vj = V32.data() + static_cast<size_t>(j0 + bj) * c_dim;
                            for (int32_t bi = 0; bi < bi_len; ++bi) {
                                const float cv = cr[bi][bj], sv = sr[bi][bj];
                                for (int32_t c = c0; c < c_dim; ++c) {
                                    ac[bi][c] += cv * vj[c];
                                    as[bi][c] += sv * vj[c];
                                }
                            }
                        }
                    }
                }
#else
                for (int32_t bj = 0; bj < bl; ++bj) {
                    const float* vj = V32.data() + static_cast<size_t>(j0 + bj) * c_dim;
                    for (int32_t bi = 0; bi < bi_len; ++bi) {
                        const float cv = cr[bi][bj], sv = sr[bi][bj];
                        float* acp = ac[bi];
                        float* asp = as[bi];
                        for (int32_t c = 0; c < c_dim; ++c) {
                            acp[c] += cv * vj[c];
                            asp[c] += sv * vj[c];
                        }
                    }
                }
#endif
            }
            for (int32_t bi = 0; bi < bi_len; ++bi) {
                double* co = CV + static_cast<size_t>(i0 + bi) * c_dim;
                double* so = SV + static_cast<size_t>(i0 + bi) * c_dim;
                for (int32_t c = 0; c < c_dim; ++c) {
                    co[c] = static_cast<double>(ac[bi][c]);
                    so[c] = static_cast<double>(as[bi][c]);
                }
            }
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
            const double* cz_row = CZ + base;
            const double* sz_row = SZ + base;
            for (int32_t c = 0; c < C_; ++c) {
                double czw = 0.0, szk = 0.0;
                const double* wc = W_.data() + static_cast<size_t>(c) * C_;
                const double* kc = Ks_T_.data() + static_cast<size_t>(c) * C_;
                for (int32_t k = 0; k < C_; ++k) {
                    czw += cz_row[k] * wc[k];
                    szk += sz_row[k] * kc[k];
                }
                double th = std::tanh((czw + B_[base + c]) * inv_tau);
                if (sech2_out) sech2_out[base + c] = 1.0 - th * th;
                double rv = Z[base + c] + sigma * szk - (X[base + c] + gi * tau * th);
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
            const double* cv_row = CV + base;
            const double* sv_row = SV + base;
            for (int32_t c = 0; c < C_; ++c) {
                double cvw = 0.0, svk = 0.0;
                const double* wc = W_.data() + static_cast<size_t>(c) * C_;
                const double* kc = Ks_T_.data() + static_cast<size_t>(c) * C_;
                for (int32_t k = 0; k < C_; ++k) {
                    cvw += cv_row[k] * wc[k];
                    svk += sv_row[k] * kc[k];
                }
                JV[base + c] = V[base + c] + sigma * svk - gi * sech2[base + c] * cvw;
            }
        }
    }

    void solve_fixed_fast(double lambda, const std::vector<double>& X,
                          const std::vector<double>& G_diag,
                          std::vector<double>& Z, double target_rel) const {
        const size_t nc = static_cast<size_t>(N_) * C_;
        const uint64_t krylov_budget = (mode_ == MODE_CSR_HUB || mode_ == MODE_DEMOD_QR)
            ? (96ull * 1024 * 1024) : (160ull * 1024 * 1024);
        const int32_t m = std::clamp<int32_t>(
            static_cast<int32_t>(krylov_budget / std::max<size_t>(1, nc * sizeof(double))), 8, 20);
        const double mu_lb = std::max(0.03, 1.0 - static_cast<double>(gamma_max_) * cur_eta_);

        std::vector<double> CZ(nc), SZ(nc), R(nc), s2(nc), dZ(nc), Z_tr(nc), R_tr(nc), s2_tr(nc), w(nc);
        std::vector<std::vector<double>> Vb(static_cast<size_t>(m + 1));

        matvec_CS(lambda, Z.data(), CZ.data(), SZ.data());
        double res = eval_residual(X, G_diag, Z.data(), CZ.data(), SZ.data(), R.data(), s2.data());
        double prev_res = 1e300;

        for (int nw = 0; nw < 16; ++nw) {
            double resp2 = 0.0;
            for (size_t i = 0; i < nc; ++i) { double d = Z[i] - X[i]; resp2 += d * d; }
            double resp = std::sqrt(resp2);
            if (nw > 0 && res / mu_lb <= target_rel * std::max(1e-12, resp)) break;

            double lin_tol = (nw == 0) ? 0.08 : std::clamp(0.4 * (res / std::max(prev_res, 1e-30)), 1e-7, 0.15);
            std::fill(dZ.begin(), dZ.end(), 0.0);
            std::vector<double> r_lin(nc);
            for (size_t i = 0; i < nc; ++i) r_lin[i] = -R[i];

            bool ldone = false;
            for (int rst = 0; rst < 14 && !ldone; ++rst) {
                double bn = vec_norm(r_lin.data(), nc);
                if (bn <= lin_tol * res || bn == 0.0) break;
                Vb[0].resize(nc);
                double inv_b = 1.0 / bn;
                for (size_t i = 0; i < nc; ++i) Vb[0][i] = r_lin[i] * inv_b;

                std::vector<double> H(static_cast<size_t>(m + 1) * m, 0.0), cs(m), sn(m), gv(m + 1, 0.0);
                gv[0] = bn;
                int32_t kd = 0;
                for (int32_t j = 0; j < m; ++j) {
                    matvec_CS(lambda, Vb[j].data(), CZ.data(), SZ.data());
                    apply_jac(G_diag, s2.data(), Vb[j].data(), CZ.data(), SZ.data(), w.data());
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
                        double ih = 1.0 / hn;
                        for (size_t idx = 0; idx < nc; ++idx) Vb[j + 1][idx] = w[idx] * ih;
                    } else {
                        std::fill(Vb[j + 1].begin(), Vb[j + 1].end(), 0.0);
                    }
                    for (int32_t i = 0; i < j; ++i) {
                        double h1 = H[static_cast<size_t>(i) * m + j], h2 = H[static_cast<size_t>(i + 1) * m + j];
                        H[static_cast<size_t>(i) * m + j] = cs[i] * h1 + sn[i] * h2;
                        H[static_cast<size_t>(i + 1) * m + j] = -sn[i] * h1 + cs[i] * h2;
                    }
                    double hjj = H[static_cast<size_t>(j) * m + j], hj1 = H[static_cast<size_t>(j + 1) * m + j];
                    double den = std::hypot(hjj, hj1);
                    cs[j] = den > 0.0 ? hjj / den : 1.0;
                    sn[j] = den > 0.0 ? hj1 / den : 0.0;
                    H[static_cast<size_t>(j) * m + j] = cs[j] * hjj + sn[j] * hj1;
                    H[static_cast<size_t>(j + 1) * m + j] = 0.0;
                    double gj = gv[j];
                    gv[j] = cs[j] * gj;
                    gv[j + 1] = -sn[j] * gj;
                    kd = j + 1;
                    if (std::abs(gv[j + 1]) <= lin_tol * res || hn <= 1e-14) { ldone = true; break; }
                }

                std::vector<double> y(kd, 0.0);
                for (int32_t i = kd - 1; i >= 0; --i) {
                    double s = gv[i];
                    for (int32_t l = i + 1; l < kd; ++l) s -= H[static_cast<size_t>(i) * m + l] * y[l];
                    double dg = H[static_cast<size_t>(i) * m + i];
                    y[i] = std::abs(dg) > 1e-30 ? s / dg : 0.0;
                }
                for (int32_t i = 0; i < kd; ++i) {
                    double yi = y[i];
                    const double* vi = Vb[i].data();
                    #pragma omp parallel for schedule(static)
                    for (size_t idx = 0; idx < nc; ++idx) dZ[idx] += yi * vi[idx];
                }
                if (!ldone) {
                    matvec_CS(lambda, dZ.data(), CZ.data(), SZ.data());
                    apply_jac(G_diag, s2.data(), dZ.data(), CZ.data(), SZ.data(), w.data());
                    for (size_t idx = 0; idx < nc; ++idx) r_lin[idx] = -R[idx] - w[idx];
                }
            }

            double alpha = 1.0;
            for (int ls = 0; ls < 5; ++ls) {
                #pragma omp parallel for schedule(static)
                for (size_t idx = 0; idx < nc; ++idx) Z_tr[idx] = Z[idx] + alpha * dZ[idx];
                matvec_CS(lambda, Z_tr.data(), CZ.data(), SZ.data());
                double r_new = eval_residual(X, G_diag, Z_tr.data(), CZ.data(), SZ.data(), R_tr.data(), s2_tr.data());
                if (r_new < (1.0 - 1e-4 * alpha) * res || ls == 4) {
                    prev_res = res;
                    res = r_new;
                    Z.swap(Z_tr);
                    R.swap(R_tr);
                    s2.swap(s2_tr);
                    break;
                }
                alpha *= 0.5;
            }
        }
    }

    int32_t N_, Dp_, C_;
    float beta_, sigma_, tau_, gamma_max_, tol_;
    int32_t num_threads_;
    Mode mode_ = MODE_DENSE_MF;
    bool high_cancel_ = false;
    bool op_valid_ = false;
    bool qr_checked_stretch_ = false;
    double op_lambda_ = 0.0;
    double cur_eta_ = 0.99;

    std::vector<int32_t> sample_rows_;
    std::vector<double> p_mean_;
    std::vector<float> P_soa_, Pt_soa_, Om_soa_, Phi_, Length_, Length2_, u32_, isq32_;
    std::vector<double> P64_soa_, Pt64_soa_, Om64_soa_, Phi64_, CosPhi_, SinPhi_, CosPsi_, SinPsi_, CosTheta_, SinTheta_;
    std::vector<double> Length2_64_, Gamma_, Ks_, Ks_T_, W_, B_, u64_, isq64_;

    // Double-Demodulated Two-Sided RRQR state
    std::vector<int32_t> col_lm_, row_lm_;
    int32_t cur_kc_ = 0, cur_kv_ = 0, cur_ks_ = 0;
    std::vector<float> cur_Qc_re_, cur_Qc_im_, cur_Vc_re_, cur_Vc_im_, cur_Qs_re_, cur_Qs_im_;
    std::vector<Cpx> cur_Gc_, cur_Hs_;

    // CSR + Hub state
    std::vector<uint8_t> is_hub_;
    std::vector<int32_t> hub_nodes_, bg_nodes_, perm_bg_;
    std::vector<Block> blocks_;
    std::vector<size_t> csr_ptr_;
    std::vector<int32_t> csr_col_;
    std::vector<float> csr_C32_, csr_S32_;
    std::vector<double> csr_C64_, csr_S64_;
    std::vector<double> hub_C_rows_, hub_S_rows_, hub_C_cols_;
    std::vector<float> hub_C_rows32_, hub_S_rows32_, hub_C_cols32_;

    // Dense FP32 cache state
    std::vector<float> dense_C32_, dense_S32_;
};

} // namespace

namespace fmm_q {

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t /*expected_queries*/,
                                      int32_t num_threads) {
    return std::make_unique<RefStrongSolver>(medium, tol, num_threads);
}

} // namespace fmm_q
