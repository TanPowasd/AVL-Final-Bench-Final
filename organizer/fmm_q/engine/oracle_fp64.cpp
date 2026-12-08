#include "protocol.hpp"

#include <algorithm>
#include <cfenv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

#if defined(__AVX2__)
#include <immintrin.h>
#endif

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace {

using namespace fmm_q_proto;

double get_peak_mem_mb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        double ws = static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
        double pf = static_cast<double>(pmc.PeakPagefileUsage) / (1024.0 * 1024.0);
        return std::max(ws, pf);
    }
    return 0.0;
#else
    struct rusage ru {};
    if (::getrusage(RUSAGE_SELF, &ru) == 0) {
        return static_cast<double>(ru.ru_maxrss) / 1024.0;
    }
    return 0.0;
#endif
}

// Anti-freeze host protection: lower priority and pin to distinct physical cores on 1 CCD
void apply_host_friendly_scheduling(int32_t num_threads, bool pin_cores) {
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    if (!pin_cores || num_threads <= 0) return;
    DWORD_PTR proc_mask = 0, sys_mask = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc_mask, &sys_mask) || proc_mask == 0) return;
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    std::vector<uint8_t> buf(len);
    std::vector<DWORD_PTR> phys_first;
    if (len > 0 && GetLogicalProcessorInformationEx(
            RelationProcessorCore,
            reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()),
            &len)) {
        size_t off = 0;
        while (off < len) {
            auto* info = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data() + off);
            if (info->Relationship == RelationProcessorCore && info->Processor.GroupCount >= 1) {
                DWORD_PTR gmask = info->Processor.GroupMask[0].Mask & proc_mask;
                if (gmask != 0) {
                    phys_first.push_back(gmask & (~gmask + 1));
                }
            }
            if (info->Size == 0) break;
            off += info->Size;
        }
    }
    DWORD_PTR mask = 0;
    int32_t picked = 0;
    for (DWORD_PTR bit : phys_first) {
        if (picked >= num_threads) break;
        mask |= bit;
        ++picked;
    }
    for (int bit = 0; bit < 64 && picked < num_threads; ++bit) {
        DWORD_PTR b = (DWORD_PTR(1) << bit);
        if ((proc_mask & b) && !(mask & b)) {
            mask |= b;
            ++picked;
        }
    }
    if (mask != 0) {
        SetProcessAffinityMask(GetCurrentProcess(), mask);
    }
#else
    (void)num_threads;
    (void)pin_cores;
#endif
}

#if defined(__AVX2__)
// Exact-precision (< 1.5 ULP) 4-wide FP64 exp(x) for x <= 0 using Cody-Waite + degree-12 Horner
inline __m256d avx2_exp_neg_pd(__m256d x) {
    const __m256d v_min = _mm256_set1_pd(-708.0);
    const __m256d mask_live = _mm256_cmp_pd(x, v_min, _CMP_GT_OQ);
    const __m256d xc = _mm256_max_pd(x, v_min);

    const __m256d log2e = _mm256_set1_pd(1.44269504088896340736);
    const __m256d ln2_hi = _mm256_set1_pd(0x1.62e42fefa3000p-1);
    const __m256d ln2_lo = _mm256_set1_pd(0x1.3de6af278ece6p-42);

    const __m256d kf = _mm256_round_pd(_mm256_mul_pd(xc, log2e), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256d r = _mm256_fnmadd_pd(kf, ln2_hi, xc);
    r = _mm256_fnmadd_pd(kf, ln2_lo, r);

    __m256d p = _mm256_set1_pd(1.0 / 479001600.0);
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 39916800.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 3628800.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 362880.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 40320.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 5040.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 720.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 120.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 24.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(1.0 / 6.0));
    p = _mm256_fmadd_pd(p, r, _mm256_set1_pd(0.5));
    const __m256d r2 = _mm256_mul_pd(r, r);
    const __m256d y = _mm256_fmadd_pd(p, r2, _mm256_add_pd(r, _mm256_set1_pd(1.0)));

    const __m128i ki32 = _mm256_cvtpd_epi32(kf);
    const __m256i ki64 = _mm256_cvtepi32_epi64(ki32);
    const __m256i exp_bits = _mm256_slli_epi64(_mm256_add_epi64(ki64, _mm256_set1_epi64x(1023)), 52);
    const __m256d pow2 = _mm256_castsi256_pd(exp_bits);
    return _mm256_and_pd(_mm256_mul_pd(y, pow2), mask_live);
}

// Exact-precision (< 1.5 ULP) 4-wide FP64 sin/cos with 3-part 60-digit Cody-Waite reduction
inline void avx2_sincos_pd(__m256d x, __m256d& s_out, __m256d& c_out) {
    const __m256d abs_mask = _mm256_castsi256_pd(_mm256_set1_epi64x(0x7FFFFFFFFFFFFFFFull));
    const __m256d ax = _mm256_and_pd(x, abs_mask);
    if (_mm256_movemask_pd(_mm256_cmp_pd(ax, _mm256_set1_pd(1e5), _CMP_GT_OQ)) != 0) {
        alignas(32) double xv[4], sv[4], cv[4];
        _mm256_store_pd(xv, x);
        for (int i = 0; i < 4; ++i) { sv[i] = std::sin(xv[i]); cv[i] = std::cos(xv[i]); }
        s_out = _mm256_load_pd(sv);
        c_out = _mm256_load_pd(cv);
        return;
    }

    const __m256d inv_pi2 = _mm256_set1_pd(0.636619772367581343075535);
    const __m256d pi2_hi  = _mm256_set1_pd(0x1.921fb54400000p+0);
    const __m256d pi2_mid = _mm256_set1_pd(0x1.0b4611a600000p-34);
    const __m256d pi2_lo  = _mm256_set1_pd(0x1.3198a2e037073p-69);

    const __m256d qf = _mm256_round_pd(_mm256_mul_pd(x, inv_pi2), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256d r = _mm256_fnmadd_pd(qf, pi2_hi, x);
    r = _mm256_fnmadd_pd(qf, pi2_mid, r);
    r = _mm256_fnmadd_pd(qf, pi2_lo, r);
    const __m256d r2 = _mm256_mul_pd(r, r);

    // sin(r) = r + r^3 * poly(r^2), degree 17
    __m256d sp = _mm256_set1_pd(1.0 / 355687428096000.0);
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(-1.0 / 1307674368000.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(1.0 / 6227020800.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(-1.0 / 39916800.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(1.0 / 362880.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(-1.0 / 5040.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(1.0 / 120.0));
    sp = _mm256_fmadd_pd(sp, r2, _mm256_set1_pd(-1.0 / 6.0));
    const __m256d s = _mm256_fmadd_pd(sp, _mm256_mul_pd(r2, r), r);

    // cos(r) = 1 - r^2/2 + r^4 * poly(r^2), degree 18
    __m256d cp = _mm256_set1_pd(-1.0 / 6402373705728000.0);
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(1.0 / 20922789888000.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(-1.0 / 87178291200.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(1.0 / 479001600.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(-1.0 / 3628800.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(1.0 / 40320.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(-1.0 / 720.0));
    cp = _mm256_fmadd_pd(cp, r2, _mm256_set1_pd(1.0 / 24.0));
    const __m256d c = _mm256_fmadd_pd(cp, _mm256_mul_pd(r2, r2), _mm256_fnmadd_pd(_mm256_set1_pd(0.5), r2, _mm256_set1_pd(1.0)));

    // Quadrant select: q_int & 3
    const __m128i qi32 = _mm256_cvtpd_epi32(qf);
    const __m256i qi64 = _mm256_cvtepi32_epi64(qi32);
    const __m256i bit0 = _mm256_slli_epi64(qi64, 63); // MSB = q & 1
    const __m256i bit1 = _mm256_slli_epi64(qi64, 62); // MSB = (q & 2) >> 1
    const __m256d swap_mask = _mm256_castsi256_pd(bit0);
    const __m256d sign_mask = _mm256_set1_pd(-0.0);
    const __m256d neg_q2 = _mm256_and_pd(_mm256_castsi256_pd(bit1), sign_mask);
    const __m256d neg_q1 = _mm256_and_pd(swap_mask, sign_mask);

    // q%4==0: (s, c), ==1: (c, -s), ==2: (-s, -c), ==3: (-c, s)
    const __m256d sv = _mm256_blendv_pd(s, c, swap_mask);
    const __m256d cv = _mm256_xor_pd(_mm256_blendv_pd(c, s, swap_mask), neg_q1);
    s_out = _mm256_xor_pd(sv, neg_q2);
    c_out = _mm256_xor_pd(cv, neg_q2);
}
#endif

#if defined(__AVX512F__) && defined(__AVX512DQ__)
// Exact-precision (< 1.5 ULP) 8-wide FP64 exp(x) for x <= 0
inline __m512d avx512_exp_neg_pd(__m512d x) {
    const __m512d v_min = _mm512_set1_pd(-708.0);
    const __mmask8 mask_live = _mm512_cmp_pd_mask(x, v_min, _CMP_GT_OQ);
    const __m512d xc = _mm512_max_pd(x, v_min);

    const __m512d log2e = _mm512_set1_pd(1.44269504088896340736);
    const __m512d ln2_hi = _mm512_set1_pd(0x1.62e42fefa3000p-1);
    const __m512d ln2_lo = _mm512_set1_pd(0x1.3de6af278ece6p-42);

    const __m512d kf = _mm512_roundscale_pd(_mm512_mul_pd(xc, log2e), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512d r = _mm512_fnmadd_pd(kf, ln2_hi, xc);
    r = _mm512_fnmadd_pd(kf, ln2_lo, r);

    __m512d p = _mm512_set1_pd(1.0 / 479001600.0);
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 39916800.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 3628800.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 362880.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 40320.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 5040.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 720.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 120.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 24.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(1.0 / 6.0));
    p = _mm512_fmadd_pd(p, r, _mm512_set1_pd(0.5));
    const __m512d r2 = _mm512_mul_pd(r, r);
    const __m512d y = _mm512_fmadd_pd(p, r2, _mm512_add_pd(r, _mm512_set1_pd(1.0)));

    const __m512i ki64 = _mm512_cvtpd_epi64(kf);
    const __m512i exp_bits = _mm512_slli_epi64(_mm512_add_epi64(ki64, _mm512_set1_epi64(1023)), 52);
    const __m512d pow2 = _mm512_castsi512_pd(exp_bits);
    return _mm512_maskz_mul_pd(mask_live, y, pow2);
}

// Exact-precision (< 1.5 ULP) 8-wide FP64 sin/cos with 3-part 60-digit Cody-Waite reduction
inline void avx512_sincos_pd(__m512d x, __m512d& s_out, __m512d& c_out) {
    const __m512d ax = _mm512_abs_pd(x);
    if (_mm512_cmp_pd_mask(ax, _mm512_set1_pd(1e5), _CMP_GT_OQ) != 0) {
        alignas(64) double xv[8], sv[8], cv[8];
        _mm512_store_pd(xv, x);
        for (int i = 0; i < 8; ++i) { sv[i] = std::sin(xv[i]); cv[i] = std::cos(xv[i]); }
        s_out = _mm512_load_pd(sv);
        c_out = _mm512_load_pd(cv);
        return;
    }

    const __m512d inv_pi2 = _mm512_set1_pd(0.636619772367581343075535);
    const __m512d pi2_hi  = _mm512_set1_pd(0x1.921fb54400000p+0);
    const __m512d pi2_mid = _mm512_set1_pd(0x1.0b4611a600000p-34);
    const __m512d pi2_lo  = _mm512_set1_pd(0x1.3198a2e037073p-69);

    const __m512d qf = _mm512_roundscale_pd(_mm512_mul_pd(x, inv_pi2), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512d r = _mm512_fnmadd_pd(qf, pi2_hi, x);
    r = _mm512_fnmadd_pd(qf, pi2_mid, r);
    r = _mm512_fnmadd_pd(qf, pi2_lo, r);
    const __m512d r2 = _mm512_mul_pd(r, r);

    __m512d sp = _mm512_set1_pd(1.0 / 355687428096000.0);
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(-1.0 / 1307674368000.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(1.0 / 6227020800.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(-1.0 / 39916800.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(1.0 / 362880.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(-1.0 / 5040.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(1.0 / 120.0));
    sp = _mm512_fmadd_pd(sp, r2, _mm512_set1_pd(-1.0 / 6.0));
    const __m512d s = _mm512_fmadd_pd(sp, _mm512_mul_pd(r2, r), r);

    __m512d cp = _mm512_set1_pd(-1.0 / 6402373705728000.0);
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(1.0 / 20922789888000.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(-1.0 / 87178291200.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(1.0 / 479001600.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(-1.0 / 3628800.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(1.0 / 40320.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(-1.0 / 720.0));
    cp = _mm512_fmadd_pd(cp, r2, _mm512_set1_pd(1.0 / 24.0));
    const __m512d c = _mm512_fmadd_pd(cp, _mm512_mul_pd(r2, r2), _mm512_fnmadd_pd(_mm512_set1_pd(0.5), r2, _mm512_set1_pd(1.0)));

    const __m512i qi64 = _mm512_cvtpd_epi64(qf);
    const __mmask8 m_bit0 = _mm512_test_epi64_mask(qi64, _mm512_set1_epi64(1));
    const __mmask8 m_bit1 = _mm512_test_epi64_mask(qi64, _mm512_set1_epi64(2));
    const __m512d sign_mask = _mm512_set1_pd(-0.0);

    const __m512d sv = _mm512_mask_blend_pd(m_bit0, s, c);
    const __m512d cv = _mm512_mask_blend_pd(m_bit0, c, _mm512_xor_pd(s, sign_mask));
    s_out = _mm512_mask_xor_pd(sv, m_bit1, sv, sign_mask);
    c_out = _mm512_mask_xor_pd(cv, m_bit1, cv, sign_mask);
}
#endif

// Tiny symmetric Jacobi eigensolver for C x C (C <= 64) in FP64
void symmetric_eigen_jacobi(int32_t C, const std::vector<double>& A_in,
                            std::vector<double>& evals, std::vector<double>& evecs) {
    std::vector<double> A = A_in;
    evecs.assign(static_cast<size_t>(C) * static_cast<size_t>(C), 0.0);
    for (int32_t i = 0; i < C; ++i) evecs[static_cast<size_t>(i) * C + i] = 1.0;

    for (int sweep = 0; sweep < 100; ++sweep) {
        double max_off = 0.0;
        for (int32_t p = 0; p < C; ++p) {
            for (int32_t q = p + 1; q < C; ++q) {
                double apq = std::abs(A[static_cast<size_t>(p) * C + q]);
                if (apq > max_off) max_off = apq;
            }
        }
        if (max_off <= 1e-15) break;

        for (int32_t p = 0; p < C; ++p) {
            for (int32_t q = p + 1; q < C; ++q) {
                double apq = A[static_cast<size_t>(p) * C + q];
                if (std::abs(apq) <= 1e-16) continue;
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
    for (int32_t i = 0; i < C; ++i) evals[static_cast<size_t>(i)] = A[static_cast<size_t>(i) * C + i];
}

double spectral_norm_general(int32_t C, const std::vector<double>& M) {
    std::vector<double> MtM(static_cast<size_t>(C) * static_cast<size_t>(C), 0.0);
    for (int32_t i = 0; i < C; ++i) {
        for (int32_t j = 0; j < C; ++j) {
            double s = 0.0;
            for (int32_t k = 0; k < C; ++k) {
                s += M[static_cast<size_t>(k) * C + i] * M[static_cast<size_t>(k) * C + j];
            }
            MtM[static_cast<size_t>(i) * C + j] = s;
        }
    }
    std::vector<double> evals, evecs;
    symmetric_eigen_jacobi(C, MtM, evals, evecs);
    double m = 0.0;
    for (double e : evals) if (e > m) m = e;
    return std::sqrt(m);
}

double spectral_norm_sym(int32_t C, const std::vector<double>& S) {
    std::vector<double> evals, evecs;
    symmetric_eigen_jacobi(C, S, evals, evecs);
    double m = 0.0;
    for (double e : evals) if (std::abs(e) > m) m = std::abs(e);
    return m;
}

struct MediumState {
    int32_t N = 0;
    int32_t Dp = 0;
    int32_t C = 0;
    double beta = 0.0;
    double sigma = 0.0;
    double tau = 0.0;
    double gamma_max = 0.0;
    double norm_W = 0.0;
    double norm_Ks = 0.0;

    // SoA layout: [Dp * N] for contiguous inner j loops
    std::vector<double> P_soa;
    std::vector<double> Omega_soa;
    std::vector<double> Phi;
    std::vector<double> Length;
    std::vector<double> Length2;
    std::vector<double> Gamma;
    std::vector<double> Ks;     // [C * C]
    std::vector<double> W;      // [C * C]
    std::vector<double> B;      // [N * C]
    std::vector<double> u;      // [Dp], unit norm in FP64

    void init_from_scenario(const ScenarioData& s) {
        N = s.N;
        Dp = s.Dp;
        C = s.C;
        if (Dp > 32) throw std::runtime_error("Dp exceeds static stack buffer limit 32");
        beta = static_cast<double>(s.beta);
        sigma = static_cast<double>(s.sigma);
        tau = static_cast<double>(s.tau);
        gamma_max = static_cast<double>(s.gamma_max);

        P_soa.resize(static_cast<size_t>(Dp) * static_cast<size_t>(N));
        Omega_soa.resize(static_cast<size_t>(Dp) * static_cast<size_t>(N));
        for (int32_t i = 0; i < N; ++i) {
            for (int32_t d = 0; d < Dp; ++d) {
                P_soa[static_cast<size_t>(d) * N + i] = static_cast<double>(s.P[static_cast<size_t>(i) * Dp + d]);
                Omega_soa[static_cast<size_t>(d) * N + i] = static_cast<double>(s.Omega[static_cast<size_t>(i) * Dp + d]);
            }
        }
        Phi.resize(static_cast<size_t>(N));
        Length.resize(static_cast<size_t>(N));
        Length2.resize(static_cast<size_t>(N));
        Gamma.resize(static_cast<size_t>(N));
        for (int32_t i = 0; i < N; ++i) {
            Phi[i] = static_cast<double>(s.Phi[i]);
            Length[i] = static_cast<double>(s.Length[i]);
            Length2[i] = Length[i] * Length[i];
            Gamma[i] = static_cast<double>(s.Gamma[i]);
            if (!std::isfinite(Length[i]) || Length[i] <= 0.0) {
                throw std::runtime_error("Invalid Length <= 0");
            }
            if (!std::isfinite(Gamma[i]) || Gamma[i] <= 0.0 || Gamma[i] > gamma_max + 1e-7) {
                throw std::runtime_error("Invalid Gamma out of (0, gamma_max]");
            }
        }
        Ks.resize(static_cast<size_t>(C) * static_cast<size_t>(C));
        W.resize(static_cast<size_t>(C) * static_cast<size_t>(C));
        for (size_t idx = 0; idx < Ks.size(); ++idx) {
            Ks[idx] = static_cast<double>(s.Ks[idx]);
            W[idx] = static_cast<double>(s.W[idx]);
        }
        for (int32_t r = 0; r < C; ++r) {
            for (int32_t c = r + 1; c < C; ++c) {
                if (std::abs(Ks[static_cast<size_t>(r) * C + c] - Ks[static_cast<size_t>(c) * C + r]) > 1e-6) {
                    throw std::runtime_error("Ks is not symmetric");
                }
            }
        }
        norm_Ks = spectral_norm_sym(C, Ks);
        norm_W = spectral_norm_general(C, W);
        if (norm_Ks > 1.0 + 1e-6 || norm_W > 1.0 + 1e-6) {
            throw std::runtime_error("Ks or W spectral norm exceeds 1");
        }

        B.resize(static_cast<size_t>(N) * static_cast<size_t>(C));
        for (size_t idx = 0; idx < B.size(); ++idx) B[idx] = static_cast<double>(s.B[idx]);

        u.resize(static_cast<size_t>(Dp));
        double unorm2 = 0.0;
        for (int32_t d = 0; d < Dp; ++d) {
            u[d] = static_cast<double>(s.EnvelopeAxis[d]);
            unorm2 += u[d] * u[d];
        }
        if (!std::isfinite(unorm2) || unorm2 <= 0.0) {
            throw std::runtime_error("EnvelopeAxis has zero or non-finite norm");
        }
        double inv_u = 1.0 / std::sqrt(unorm2);
        for (int32_t d = 0; d < Dp; ++d) u[d] *= inv_u;
    }

    void apply_patch(const QueryData& qd) {
        for (int32_t k = 0; k < qd.patch_count; ++k) {
            const int32_t idx = qd.node[static_cast<size_t>(k)];
            for (int32_t d = 0; d < Dp; ++d) {
                P_soa[static_cast<size_t>(d) * N + idx] =
                    static_cast<double>(qd.P[static_cast<size_t>(k) * Dp + d]);
                Omega_soa[static_cast<size_t>(d) * N + idx] =
                    static_cast<double>(qd.Omega[static_cast<size_t>(k) * Dp + d]);
            }
            Phi[idx] = static_cast<double>(qd.Phi[static_cast<size_t>(k)]);
            Length[idx] = static_cast<double>(qd.Length[static_cast<size_t>(k)]);
            if (!std::isfinite(Length[idx]) || Length[idx] <= 0.0) {
                throw std::runtime_error("Patched Length <= 0");
            }
            Length2[idx] = Length[idx] * Length[idx];
        }
    }

    // Compute degrees s_i(lambda), inv_sqrt_s[i], eta, max_i t_i(lambda), and node achieving max t_i
    void compute_degrees(double lambda,
                         std::vector<double>& s_out,
                         std::vector<double>& inv_sqrt_s_out,
                         double& eta_out,
                         double& max_t_out,
                         int32_t& argmax_t_out,
                         double& max_b_out,
                         bool exact_libm = false) const {
        s_out.resize(static_cast<size_t>(N));
        inv_sqrt_s_out.resize(static_cast<size_t>(N));
        std::vector<double> t_arr(static_cast<size_t>(N), 0.0);
        std::vector<double> bmax_arr(static_cast<size_t>(N), 0.0);

        const int32_t n = N;
        const int32_t dp = Dp;
        const double b_damp = beta;
        const double* P = P_soa.data();
        const double* L2 = Length2.data();
        const double* uv = u.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            double pi[32];
            for (int32_t d = 0; d < dp; ++d) pi[d] = P[static_cast<size_t>(d) * n + i];
            const double l2i = L2[i];

            double d_sum = 0.0;
            double tb_sum = 0.0;
            double local_bmax = 0.0;

            int32_t j = 0;
#if defined(__AVX512F__) && defined(__AVX512DQ__)
            if (!exact_libm) {
                const __m512d v_l2i = _mm512_set1_pd(l2i);
                const __m512d v_lam = _mm512_set1_pd(lambda);
                const __m512d v_one = _mm512_set1_pd(1.0);
                const __m512d v_zero = _mm512_setzero_pd();
                const __m512d v_neg60 = _mm512_set1_pd(-60.0);
                __m512d v_dsum = v_zero;
                __m512d v_tbsum = v_zero;
                __m512d v_bmax = v_zero;
                for (; j + 8 <= n; j += 8) {
                    __m512d d2 = v_zero;
                    __m512d ud = v_zero;
                    for (int32_t d = 0; d < dp; ++d) {
                        __m512d pj = _mm512_loadu_pd(P + static_cast<size_t>(d) * n + j);
                        __m512d df = _mm512_sub_pd(pj, _mm512_set1_pd(pi[d]));
                        d2 = _mm512_fmadd_pd(df, df, d2);
                        ud = _mm512_fmadd_pd(_mm512_set1_pd(uv[d]), df, ud);
                    }
                    __m512d l2j = _mm512_loadu_pd(L2 + j);
                    __m512d inv_sc = _mm512_div_pd(v_one, _mm512_add_pd(v_l2i, l2j));
                    __m512d bij = _mm512_mul_pd(_mm512_mul_pd(ud, ud), inv_sc);
                    __m512d expo = _mm512_sub_pd(v_zero, _mm512_fmadd_pd(v_lam, bij, _mm512_mul_pd(d2, inv_sc)));
                    const bool has_diag = (i >= j && i < j + 8);
                    if (!has_diag && _mm512_cmp_pd_mask(expo, v_neg60, _CMP_LT_OQ) == 0xFF) {
                        v_bmax = _mm512_max_pd(v_bmax, bij);
                        continue;
                    }
                    __m512d aij = avx512_exp_neg_pd(expo);
                    if (has_diag) {
                        const __mmask8 keep = static_cast<__mmask8>(~(1u << (i - j)));
                        aij = _mm512_maskz_mov_pd(keep, aij);
                        bij = _mm512_maskz_mov_pd(keep, bij);
                    }
                    v_dsum = _mm512_add_pd(v_dsum, aij);
                    v_tbsum = _mm512_fmadd_pd(bij, aij, v_tbsum);
                    v_bmax = _mm512_max_pd(v_bmax, bij);
                }
                d_sum += _mm512_reduce_add_pd(v_dsum);
                tb_sum += _mm512_reduce_add_pd(v_tbsum);
                local_bmax = std::max(local_bmax, _mm512_reduce_max_pd(v_bmax));
            }
#elif defined(__AVX2__)
            if (!exact_libm) {
                const __m256d v_l2i = _mm256_set1_pd(l2i);
                const __m256d v_lam = _mm256_set1_pd(lambda);
                const __m256d v_one = _mm256_set1_pd(1.0);
                const __m256d v_zero = _mm256_setzero_pd();
                const __m256d v_neg60 = _mm256_set1_pd(-60.0);
                __m256d v_dsum = _mm256_setzero_pd();
                __m256d v_tbsum = _mm256_setzero_pd();
                __m256d v_bmax = _mm256_setzero_pd();
                for (; j + 4 <= n; j += 4) {
                    __m256d d2 = _mm256_setzero_pd();
                    __m256d ud = _mm256_setzero_pd();
                    for (int32_t d = 0; d < dp; ++d) {
                        __m256d pj = _mm256_loadu_pd(P + static_cast<size_t>(d) * n + j);
                        __m256d df = _mm256_sub_pd(pj, _mm256_set1_pd(pi[d]));
                        d2 = _mm256_fmadd_pd(df, df, d2);
                        ud = _mm256_fmadd_pd(_mm256_set1_pd(uv[d]), df, ud);
                    }
                    __m256d l2j = _mm256_loadu_pd(L2 + j);
                    __m256d inv_sc = _mm256_div_pd(v_one, _mm256_add_pd(v_l2i, l2j));
                    __m256d bij = _mm256_mul_pd(_mm256_mul_pd(ud, ud), inv_sc);
                    __m256d expo = _mm256_sub_pd(v_zero, _mm256_fmadd_pd(v_lam, bij, _mm256_mul_pd(d2, inv_sc)));
                    const bool has_diag = (i >= j && i < j + 4);
                    if (!has_diag && _mm256_movemask_pd(_mm256_cmp_pd(expo, v_neg60, _CMP_LT_OQ)) == 0xF) {
                        v_bmax = _mm256_max_pd(v_bmax, bij);
                        continue;
                    }
                    __m256d aij = avx2_exp_neg_pd(expo);
                    if (has_diag) {
                        alignas(32) double aa[4], bb[4];
                        _mm256_store_pd(aa, aij);
                        _mm256_store_pd(bb, bij);
                        aa[i - j] = 0.0;
                        bb[i - j] = 0.0;
                        aij = _mm256_load_pd(aa);
                        bij = _mm256_load_pd(bb);
                    }
                    v_dsum = _mm256_add_pd(v_dsum, aij);
                    v_tbsum = _mm256_fmadd_pd(bij, aij, v_tbsum);
                    v_bmax = _mm256_max_pd(v_bmax, bij);
                }
                alignas(32) double ds4[4], tb4[4], bm4[4];
                _mm256_store_pd(ds4, v_dsum);
                _mm256_store_pd(tb4, v_tbsum);
                _mm256_store_pd(bm4, v_bmax);
                for (int lane = 0; lane < 4; ++lane) {
                    d_sum += ds4[lane];
                    tb_sum += tb4[lane];
                    if (bm4[lane] > local_bmax) local_bmax = bm4[lane];
                }
            }
#endif
            for (; j < n; ++j) {
                if (j == i) continue;
                double dist2 = 0.0;
                double udot = 0.0;
                for (int32_t d = 0; d < dp; ++d) {
                    double diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                    dist2 += diff * diff;
                    udot += uv[d] * diff;
                }
                const double inv_scale = 1.0 / (l2i + L2[j]);
                const double h_ij = dist2 * inv_scale;
                const double b_ij = (udot * udot) * inv_scale;
                if (b_ij > local_bmax) local_bmax = b_ij;
                const double expo = -h_ij - lambda * b_ij;
                if (expo < -745.0) continue;
                const double a_ij = std::exp(expo);
                d_sum += a_ij;
                tb_sum += b_ij * a_ij;
            }
            const double si = b_damp + d_sum;
            s_out[i] = si;
            inv_sqrt_s_out[i] = 1.0 / std::sqrt(si);
            t_arr[i] = tb_sum / si;
            bmax_arr[i] = local_bmax;
        }

        double eta = 0.0;
        double max_t = 0.0;
        int32_t argmax_t = 0;
        double max_b = 0.0;
        for (int32_t i = 0; i < n; ++i) {
            double r = (s_out[i] - b_damp) / s_out[i];
            if (r > eta) eta = r;
            if (t_arr[i] > max_t) { max_t = t_arr[i]; argmax_t = i; }
            if (bmax_arr[i] > max_b) max_b = bmax_arr[i];
        }
        eta_out = eta;
        max_t_out = max_t;
        argmax_t_out = argmax_t;
        max_b_out = max_b;
    }

    // Tile-fused matrix-free twin-kernel matvec:
    // CV = C(lambda) @ V, SV = S(lambda) @ V, where V has shape [N, K] row-major.
    void matvec_CS(double lambda,
                   const std::vector<double>& inv_sqrt_s,
                   const double* V,
                   double* CV,
                   double* SV,
                   int32_t K,
                   bool exact_libm = false) const {
        static constexpr int32_t BI = 32;
        static constexpr int32_t BJ = 64;
        const int32_t n = N;
        const int32_t dp = Dp;
        const double* P = P_soa.data();
        const double* Om = Omega_soa.data();
        const double* Ph = Phi.data();
        const double* L2 = Length2.data();
        const double* uv = u.data();
        const double* isq = inv_sqrt_s.data();

        #pragma omp parallel for schedule(static)
        for (int32_t i0 = 0; i0 < n; i0 += BI) {
            const int32_t i1 = std::min(i0 + BI, n);
            const int32_t bi_len = i1 - i0;
            std::vector<double> acc_c(static_cast<size_t>(bi_len) * K, 0.0);
            std::vector<double> acc_s(static_cast<size_t>(bi_len) * K, 0.0);
            alignas(64) double c_row[BJ];
            alignas(64) double s_row[BJ];

            double pi_buf[BI][32];
            double omi_buf[BI][32];
            double phi_buf[BI];
            double l2i_buf[BI];
            double isqi_buf[BI];
            for (int32_t bi = 0; bi < bi_len; ++bi) {
                const int32_t i = i0 + bi;
                for (int32_t d = 0; d < dp; ++d) {
                    pi_buf[bi][d] = P[static_cast<size_t>(d) * n + i];
                    omi_buf[bi][d] = Om[static_cast<size_t>(d) * n + i];
                }
                phi_buf[bi] = Ph[i];
                l2i_buf[bi] = L2[i];
                isqi_buf[bi] = isq[i];
            }

            alignas(64) double pj_soa[32][BJ];
            alignas(64) double omj_soa[32][BJ];
            alignas(64) double phj_buf[BJ];
            alignas(64) double l2j_buf[BJ];
            alignas(64) double isqj_buf[BJ];

            for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                const int32_t j1 = std::min(j0 + BJ, n);
                const int32_t bj_len = j1 - j0;
                for (int32_t d = 0; d < dp; ++d) {
                    const double* pd = P + static_cast<size_t>(d) * n + j0;
                    const double* od = Om + static_cast<size_t>(d) * n + j0;
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        pj_soa[d][bj] = pd[bj];
                        omj_soa[d][bj] = od[bj];
                    }
                }
                for (int32_t bj = 0; bj < bj_len; ++bj) {
                    const int32_t j = j0 + bj;
                    phj_buf[bj] = Ph[j];
                    l2j_buf[bj] = L2[j];
                    isqj_buf[bj] = isq[j];
                }

                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    const int32_t i = i0 + bi;
                    const double* pi = pi_buf[bi];
                    const double* omi = omi_buf[bi];
                    const double ph_i = phi_buf[bi];
                    const double l2_i = l2i_buf[bi];
                    const double isq_i = isqi_buf[bi];

                    int32_t bj = 0;
#if defined(__AVX512F__) && defined(__AVX512DQ__)
                    if (!exact_libm) {
                        const __m512d v_l2i = _mm512_set1_pd(l2_i);
                        const __m512d v_phi = _mm512_set1_pd(ph_i);
                        const __m512d v_isqi = _mm512_set1_pd(isq_i);
                        const __m512d v_lam = _mm512_set1_pd(lambda);
                        const __m512d v_half = _mm512_set1_pd(0.5);
                        const __m512d v_one = _mm512_set1_pd(1.0);
                        const __m512d v_zero = _mm512_setzero_pd();
                        const __m512d v_neg60 = _mm512_set1_pd(-60.0);

                        for (; bj + 8 <= bj_len; bj += 8) {
                            __m512d dist2 = v_zero;
                            __m512d udot = v_zero;
                            __m512d wc = v_zero;
                            __m512d ws = v_zero;
                            for (int32_t d = 0; d < dp; ++d) {
                                __m512d diff = _mm512_sub_pd(_mm512_load_pd(pj_soa[d] + bj), _mm512_set1_pd(pi[d]));
                                __m512d omi_v = _mm512_set1_pd(omi[d]);
                                __m512d omj = _mm512_load_pd(omj_soa[d] + bj);
                                dist2 = _mm512_fmadd_pd(diff, diff, dist2);
                                udot = _mm512_fmadd_pd(_mm512_set1_pd(uv[d]), diff, udot);
                                wc = _mm512_fmadd_pd(omi_v, diff, wc);
                                ws = _mm512_fmadd_pd(_mm512_add_pd(omi_v, omj), diff, ws);
                            }
                            __m512d inv_sc = _mm512_div_pd(v_one, _mm512_add_pd(v_l2i, _mm512_load_pd(l2j_buf + bj)));
                            __m512d expo = _mm512_sub_pd(v_zero, _mm512_mul_pd(_mm512_fmadd_pd(v_lam, _mm512_mul_pd(udot, udot), dist2), inv_sc));
                            if (_mm512_cmp_pd_mask(expo, v_neg60, _CMP_LT_OQ) == 0xFF) {
                                _mm512_store_pd(c_row + bj, v_zero);
                                _mm512_store_pd(s_row + bj, v_zero);
                                continue;
                            }
                            __m512d amp = _mm512_mul_pd(_mm512_mul_pd(avx512_exp_neg_pd(expo), v_isqi), _mm512_load_pd(isqj_buf + bj));
                            __m512d dphi = _mm512_sub_pd(v_phi, _mm512_load_pd(phj_buf + bj));

                            __m512d sc_d, cc_v, ss_v, cs_d;
                            avx512_sincos_pd(_mm512_add_pd(wc, dphi), sc_d, cc_v);
                            avx512_sincos_pd(_mm512_fmadd_pd(v_half, ws, dphi), ss_v, cs_d);
                            _mm512_store_pd(c_row + bj, _mm512_mul_pd(amp, cc_v));
                            _mm512_store_pd(s_row + bj, _mm512_mul_pd(amp, ss_v));
                        }
                    }
#elif defined(__AVX2__)
                    if (!exact_libm) {
                        const __m256d v_l2i = _mm256_set1_pd(l2_i);
                        const __m256d v_phi = _mm256_set1_pd(ph_i);
                        const __m256d v_isqi = _mm256_set1_pd(isq_i);
                        const __m256d v_lam = _mm256_set1_pd(lambda);
                        const __m256d v_half = _mm256_set1_pd(0.5);
                        const __m256d v_one = _mm256_set1_pd(1.0);
                        const __m256d v_zero = _mm256_setzero_pd();
                        const __m256d v_neg60 = _mm256_set1_pd(-60.0);

                        for (; bj + 4 <= bj_len; bj += 4) {
                            __m256d dist2 = _mm256_setzero_pd();
                            __m256d udot = _mm256_setzero_pd();
                            for (int32_t d = 0; d < dp; ++d) {
                                __m256d pj = _mm256_load_pd(pj_soa[d] + bj);
                                __m256d diff = _mm256_sub_pd(pj, _mm256_set1_pd(pi[d]));
                                dist2 = _mm256_fmadd_pd(diff, diff, dist2);
                                udot = _mm256_fmadd_pd(_mm256_set1_pd(uv[d]), diff, udot);
                            }
                            __m256d inv_sc = _mm256_div_pd(v_one, _mm256_add_pd(v_l2i, _mm256_load_pd(l2j_buf + bj)));
                            __m256d expo = _mm256_sub_pd(v_zero, _mm256_mul_pd(_mm256_fmadd_pd(v_lam, _mm256_mul_pd(udot, udot), dist2), inv_sc));
                            if (_mm256_movemask_pd(_mm256_cmp_pd(expo, v_neg60, _CMP_LT_OQ)) == 0xF) {
                                _mm256_store_pd(c_row + bj, v_zero);
                                _mm256_store_pd(s_row + bj, v_zero);
                                continue;
                            }
                            __m256d wc = _mm256_setzero_pd();
                            __m256d ws = _mm256_setzero_pd();
                            for (int32_t d = 0; d < dp; ++d) {
                                __m256d diff = _mm256_sub_pd(_mm256_load_pd(pj_soa[d] + bj), _mm256_set1_pd(pi[d]));
                                __m256d omj = _mm256_load_pd(omj_soa[d] + bj);
                                __m256d omi_v = _mm256_set1_pd(omi[d]);
                                wc = _mm256_fmadd_pd(omi_v, diff, wc);
                                ws = _mm256_fmadd_pd(_mm256_add_pd(omi_v, omj), diff, ws);
                            }
                            __m256d amp = _mm256_mul_pd(_mm256_mul_pd(avx2_exp_neg_pd(expo), v_isqi), _mm256_load_pd(isqj_buf + bj));
                            __m256d dphi = _mm256_sub_pd(v_phi, _mm256_load_pd(phj_buf + bj));

                            __m256d sc_d, cc_v, ss_v, cs_d;
                            avx2_sincos_pd(_mm256_add_pd(wc, dphi), sc_d, cc_v);
                            avx2_sincos_pd(_mm256_fmadd_pd(v_half, ws, dphi), ss_v, cs_d);
                            _mm256_store_pd(c_row + bj, _mm256_mul_pd(amp, cc_v));
                            _mm256_store_pd(s_row + bj, _mm256_mul_pd(amp, ss_v));
                        }
                    }
#endif
                    for (; bj < bj_len; ++bj) {
                        const int32_t j = j0 + bj;
                        if (i == j) {
                            c_row[bj] = 0.0;
                            s_row[bj] = 0.0;
                            continue;
                        }
                        double dist2 = 0.0;
                        double udot = 0.0;
                        for (int32_t d = 0; d < dp; ++d) {
                            double diff = pj_soa[d][bj] - pi[d];
                            dist2 += diff * diff;
                            udot += uv[d] * diff;
                        }
                        const double inv_scale = 1.0 / (l2_i + l2j_buf[bj]);
                        const double expo = -(dist2 + lambda * (udot * udot)) * inv_scale;
                        if (expo < -745.0) {
                            c_row[bj] = 0.0;
                            s_row[bj] = 0.0;
                            continue;
                        }
                        double w_c = 0.0;
                        double w_s = 0.0;
                        for (int32_t d = 0; d < dp; ++d) {
                            double diff = pj_soa[d][bj] - pi[d];
                            w_c += omi[d] * diff;
                            w_s += (omi[d] + omj_soa[d][bj]) * diff;
                        }
                        const double amp = std::exp(expo) * isq_i * isqj_buf[bj];
                        const double dphi = ph_i - phj_buf[bj];
                        c_row[bj] = amp * std::cos(w_c + dphi);
                        s_row[bj] = amp * std::sin(0.5 * w_s + dphi);
                    }
                    if (i >= j0 && i < j1) {
                        c_row[i - j0] = 0.0;
                        s_row[i - j0] = 0.0;
                    }

                    double* ac = acc_c.data() + static_cast<size_t>(bi) * K;
                    double* as = acc_s.data() + static_cast<size_t>(bi) * K;
#if defined(__AVX512F__)
                    int32_t k0 = 0;
                    for (; k0 + 8 <= K; k0 += 8) {
                        __m512d vc = _mm512_loadu_pd(ac + k0);
                        __m512d vs = _mm512_loadu_pd(as + k0);
                        for (int32_t bji = 0; bji < bj_len; ++bji) {
                            const double cv = c_row[bji];
                            const double sv = s_row[bji];
                            if (cv == 0.0 && sv == 0.0) continue;
                            __m512d vv = _mm512_loadu_pd(V + static_cast<size_t>(j0 + bji) * K + k0);
                            vc = _mm512_fmadd_pd(_mm512_set1_pd(cv), vv, vc);
                            vs = _mm512_fmadd_pd(_mm512_set1_pd(sv), vv, vs);
                        }
                        _mm512_storeu_pd(ac + k0, vc);
                        _mm512_storeu_pd(as + k0, vs);
                    }
                    if (k0 < K) {
                        for (int32_t bji = 0; bji < bj_len; ++bji) {
                            const double cv = c_row[bji];
                            const double sv = s_row[bji];
                            if (cv == 0.0 && sv == 0.0) continue;
                            const double* vj = V + static_cast<size_t>(j0 + bji) * K;
                            for (int32_t k = k0; k < K; ++k) {
                                ac[k] += cv * vj[k];
                                as[k] += sv * vj[k];
                            }
                        }
                    }
#else
                    for (int32_t bji = 0; bji < bj_len; ++bji) {
                        const double cv = c_row[bji];
                        const double sv = s_row[bji];
                        if (cv == 0.0 && sv == 0.0) continue;
                        const double* vj = V + static_cast<size_t>(j0 + bji) * K;
                        for (int32_t k = 0; k < K; ++k) {
                            ac[k] += cv * vj[k];
                            as[k] += sv * vj[k];
                        }
                    }
#endif
                }
            }

            std::memcpy(CV + static_cast<size_t>(i0) * K, acc_c.data(), acc_c.size() * sizeof(double));
            std::memcpy(SV + static_cast<size_t>(i0) * K, acc_s.data(), acc_s.size() * sizeof(double));
        }
    }

    // Matrix-free quantized symmetric INT8 twin-kernel matvec + certified upper bound on ||C_tilde||_2
    // Per §3.4: row-wise max-abs / 127 scaling, ties-to-even rounding, zero row stays zero;
    // dispersive kernel dequantized then skew-symmetrized: S_tilde = 0.5 * (S_q - S_q^T).
    struct QuantizedStats {
        double c_tilde_norm_bound = 0.0;
        double s_tilde_norm_bound = 0.0;
        std::vector<double> c_scale; // [N]
        std::vector<double> s_scale; // [N]
    };

    QuantizedStats prepare_quantized_int8(double lambda,
                                          const std::vector<double>& inv_sqrt_s,
                                          double exact_eta) const {
        const int32_t n = N;
        const int32_t dp = Dp;
        const double* P = P_soa.data();
        const double* Om = Omega_soa.data();
        const double* Ph = Phi.data();
        const double* L2 = Length2.data();
        const double* uv = u.data();
        const double* isq = inv_sqrt_s.data();

        QuantizedStats qs;
        qs.c_scale.assign(static_cast<size_t>(n), 0.0);
        qs.s_scale.assign(static_cast<size_t>(n), 0.0);

        // Pass 1: find per-row max abs of C and S (AVX2-accelerated with exact underflow skip)
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < n; ++i) {
            double pi[32], omi[32];
            for (int32_t d = 0; d < dp; ++d) {
                pi[d] = P[static_cast<size_t>(d) * n + i];
                omi[d] = Om[static_cast<size_t>(d) * n + i];
            }
            const double ph_i = Ph[i];
            const double l2_i = L2[i];
            const double isq_i = isq[i];
            double cmax = 0.0, smax = 0.0;
            int32_t j = 0;
#if defined(__AVX2__)
            {
                const __m256d v_l2i = _mm256_set1_pd(l2_i);
                const __m256d v_phi = _mm256_set1_pd(ph_i);
                const __m256d v_isqi = _mm256_set1_pd(isq_i);
                const __m256d v_lam = _mm256_set1_pd(lambda);
                const __m256d v_half = _mm256_set1_pd(0.5);
                const __m256d v_one = _mm256_set1_pd(1.0);
                const __m256d v_zero = _mm256_setzero_pd();
                const __m256d v_neg60 = _mm256_set1_pd(-60.0);
                const __m256d abs_mask = _mm256_castsi256_pd(_mm256_set1_epi64x(0x7FFFFFFFFFFFFFFFull));
                __m256d vcmax = v_zero;
                __m256d vsmax = v_zero;
                for (; j + 4 <= n; j += 4) {
                    __m256d dist2 = v_zero;
                    __m256d udot = v_zero;
                    for (int32_t d = 0; d < dp; ++d) {
                        __m256d pj = _mm256_loadu_pd(P + static_cast<size_t>(d) * n + j);
                        __m256d diff = _mm256_sub_pd(pj, _mm256_set1_pd(pi[d]));
                        dist2 = _mm256_fmadd_pd(diff, diff, dist2);
                        udot = _mm256_fmadd_pd(_mm256_set1_pd(uv[d]), diff, udot);
                    }
                    __m256d inv_sc = _mm256_div_pd(v_one, _mm256_add_pd(v_l2i, _mm256_loadu_pd(L2 + j)));
                    __m256d expo = _mm256_sub_pd(v_zero, _mm256_mul_pd(_mm256_fmadd_pd(v_lam, _mm256_mul_pd(udot, udot), dist2), inv_sc));
                    if (_mm256_movemask_pd(_mm256_cmp_pd(expo, v_neg60, _CMP_LT_OQ)) == 0xF) continue;
                    __m256d wc = v_zero;
                    __m256d ws = v_zero;
                    for (int32_t d = 0; d < dp; ++d) {
                        __m256d diff = _mm256_sub_pd(_mm256_loadu_pd(P + static_cast<size_t>(d) * n + j), _mm256_set1_pd(pi[d]));
                        __m256d omi_v = _mm256_set1_pd(omi[d]);
                        __m256d omj = _mm256_loadu_pd(Om + static_cast<size_t>(d) * n + j);
                        wc = _mm256_fmadd_pd(omi_v, diff, wc);
                        ws = _mm256_fmadd_pd(_mm256_add_pd(omi_v, omj), diff, ws);
                    }
                    __m256d amp = _mm256_mul_pd(_mm256_mul_pd(avx2_exp_neg_pd(expo), v_isqi), _mm256_loadu_pd(isq + j));
                    __m256d dphi = _mm256_sub_pd(v_phi, _mm256_loadu_pd(Ph + j));
                    __m256d sc_d, cc_v, ss_v, cs_d;
                    avx2_sincos_pd(_mm256_add_pd(wc, dphi), sc_d, cc_v);
                    avx2_sincos_pd(_mm256_fmadd_pd(v_half, ws, dphi), ss_v, cs_d);
                    __m256d acv = _mm256_and_pd(_mm256_mul_pd(amp, cc_v), abs_mask);
                    __m256d asv = _mm256_and_pd(_mm256_mul_pd(amp, ss_v), abs_mask);
                    if (i >= j && i < j + 4) {
                        alignas(32) double ca[4], sa[4];
                        _mm256_store_pd(ca, acv);
                        _mm256_store_pd(sa, asv);
                        ca[i - j] = 0.0;
                        sa[i - j] = 0.0;
                        acv = _mm256_load_pd(ca);
                        asv = _mm256_load_pd(sa);
                    }
                    vcmax = _mm256_max_pd(vcmax, acv);
                    vsmax = _mm256_max_pd(vsmax, asv);
                }
                alignas(32) double cm4[4], sm4[4];
                _mm256_store_pd(cm4, vcmax);
                _mm256_store_pd(sm4, vsmax);
                for (int lane = 0; lane < 4; ++lane) {
                    if (cm4[lane] > cmax) cmax = cm4[lane];
                    if (sm4[lane] > smax) smax = sm4[lane];
                }
            }
#endif
            for (; j < n; ++j) {
                if (i == j) continue;
                double dist2 = 0.0, udot = 0.0, wc = 0.0, ws = 0.0;
                for (int32_t d = 0; d < dp; ++d) {
                    double diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                    dist2 += diff * diff;
                    udot += uv[d] * diff;
                    wc += omi[d] * diff;
                    ws += (omi[d] + Om[static_cast<size_t>(d) * n + j]) * diff;
                }
                const double inv_scale = 1.0 / (l2_i + L2[j]);
                const double expo = -(dist2 + lambda * udot * udot) * inv_scale;
                if (expo < -60.0) continue;
                const double amp = std::exp(expo) * isq_i * isq[j];
                const double dphi = ph_i - Ph[j];
                const double cval = std::abs(amp * std::cos(wc + dphi));
                const double sval = std::abs(amp * std::sin(0.5 * ws + dphi));
                if (cval > cmax) cmax = cval;
                if (sval > smax) smax = sval;
            }
            qs.c_scale[i] = cmax / 127.0;
            qs.s_scale[i] = smax / 127.0;
        }

        // Pass 2: compute certified upper bound on ||C_tilde||_2 via
        // min(sqrt(||C_tilde||_1 * ||C_tilde||_inf), eta + min(||Delta||_F, sqrt(||Delta||_1 * ||Delta||_inf)))
        std::vector<double> c_row_l1(static_cast<size_t>(n), 0.0);
        std::vector<double> c_col_l1(static_cast<size_t>(n), 0.0);
        std::vector<double> d_row_l1(static_cast<size_t>(n), 0.0);
        std::vector<double> d_col_l1(static_cast<size_t>(n), 0.0);
        double d_frob2 = 0.0;

        #pragma omp parallel
        {
            std::fesetround(FE_TONEAREST);
            std::vector<double> loc_ccol(static_cast<size_t>(n), 0.0);
            std::vector<double> loc_dcol(static_cast<size_t>(n), 0.0);
            double loc_df2 = 0.0;

            #pragma omp for schedule(static)
            for (int32_t i = 0; i < n; ++i) {
                double pi[32], omi[32];
                for (int32_t d = 0; d < dp; ++d) {
                    pi[d] = P[static_cast<size_t>(d) * n + i];
                    omi[d] = Om[static_cast<size_t>(d) * n + i];
                }
                const double ph_i = Ph[i];
                const double l2_i = L2[i];
                const double isq_i = isq[i];
                const double sc = qs.c_scale[i];
                const double inv_sc = (sc > 0.0) ? (1.0 / sc) : 0.0;

                double cr = 0.0, dr = 0.0;
                int32_t j = 0;
#if defined(__AVX2__)
                {
                    const __m256d v_l2i = _mm256_set1_pd(l2_i);
                    const __m256d v_phi = _mm256_set1_pd(ph_i);
                    const __m256d v_isqi = _mm256_set1_pd(isq_i);
                    const __m256d v_lam = _mm256_set1_pd(lambda);
                    const __m256d v_one = _mm256_set1_pd(1.0);
                    const __m256d v_zero = _mm256_setzero_pd();
                    const __m256d v_neg60 = _mm256_set1_pd(-60.0);
                    const __m256d v_sc = _mm256_set1_pd(sc);
                    const __m256d v_inv_sc = _mm256_set1_pd(inv_sc);
                    const __m256d v_lo = _mm256_set1_pd(-127.0);
                    const __m256d v_hi = _mm256_set1_pd(127.0);
                    for (; j + 4 <= n; j += 4) {
                        __m256d dist2 = v_zero;
                        __m256d udot = v_zero;
                        for (int32_t d = 0; d < dp; ++d) {
                            __m256d pj = _mm256_loadu_pd(P + static_cast<size_t>(d) * n + j);
                            __m256d diff = _mm256_sub_pd(pj, _mm256_set1_pd(pi[d]));
                            dist2 = _mm256_fmadd_pd(diff, diff, dist2);
                            udot = _mm256_fmadd_pd(_mm256_set1_pd(uv[d]), diff, udot);
                        }
                        __m256d inv_s = _mm256_div_pd(v_one, _mm256_add_pd(v_l2i, _mm256_loadu_pd(L2 + j)));
                        __m256d expo = _mm256_sub_pd(v_zero, _mm256_mul_pd(_mm256_fmadd_pd(v_lam, _mm256_mul_pd(udot, udot), dist2), inv_s));
                        if (_mm256_movemask_pd(_mm256_cmp_pd(expo, v_neg60, _CMP_LT_OQ)) == 0xF) continue;
                        __m256d wc = v_zero;
                        for (int32_t d = 0; d < dp; ++d) {
                            __m256d diff = _mm256_sub_pd(_mm256_loadu_pd(P + static_cast<size_t>(d) * n + j), _mm256_set1_pd(pi[d]));
                            wc = _mm256_fmadd_pd(_mm256_set1_pd(omi[d]), diff, wc);
                        }
                        __m256d amp = _mm256_mul_pd(_mm256_mul_pd(avx2_exp_neg_pd(expo), v_isqi), _mm256_loadu_pd(isq + j));
                        __m256d dphi = _mm256_sub_pd(v_phi, _mm256_loadu_pd(Ph + j));
                        __m256d sc_d, cc_v;
                        avx2_sincos_pd(_mm256_add_pd(wc, dphi), sc_d, cc_v);
                        __m256d ce = _mm256_mul_pd(amp, cc_v);
                        __m256d cq = v_zero;
                        if (sc > 0.0) {
                            __m256d qv = _mm256_round_pd(_mm256_mul_pd(ce, v_inv_sc), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
                            qv = _mm256_min_pd(_mm256_max_pd(qv, v_lo), v_hi);
                            cq = _mm256_mul_pd(qv, v_sc);
                        }
                        alignas(32) double ce4[4], cq4[4];
                        _mm256_store_pd(ce4, ce);
                        _mm256_store_pd(cq4, cq);
                        for (int lane = 0; lane < 4; ++lane) {
                            const int32_t jj = j + lane;
                            if (jj == i) continue;
                            const double acq = std::abs(cq4[lane]);
                            const double err = std::abs(cq4[lane] - ce4[lane]);
                            cr += acq;
                            loc_ccol[jj] += acq;
                            dr += err;
                            loc_dcol[jj] += err;
                            loc_df2 += err * err;
                        }
                    }
                }
#endif
                for (; j < n; ++j) {
                    if (i == j) continue;
                    double dist2 = 0.0, udot = 0.0, wc = 0.0;
                    for (int32_t d = 0; d < dp; ++d) {
                        double diff = P[static_cast<size_t>(d) * n + j] - pi[d];
                        dist2 += diff * diff;
                        udot += uv[d] * diff;
                        wc += omi[d] * diff;
                    }
                    const double inv_scale = 1.0 / (l2_i + L2[j]);
                    const double expo = -(dist2 + lambda * udot * udot) * inv_scale;
                    if (expo < -60.0) continue;
                    const double amp = std::exp(expo) * isq_i * isq[j];
                    const double c_exact = amp * std::cos(wc + (ph_i - Ph[j]));
                    double c_q = 0.0;
                    if (sc > 0.0) {
                        double qv = std::nearbyint(c_exact * inv_sc);
                        qv = std::clamp(qv, -127.0, 127.0);
                        c_q = qv * sc;
                    }
                    const double err = std::abs(c_q - c_exact);
                    const double acq = std::abs(c_q);
                    cr += acq;
                    loc_ccol[j] += acq;
                    dr += err;
                    loc_dcol[j] += err;
                    loc_df2 += err * err;
                }
                c_row_l1[i] = cr;
                d_row_l1[i] = dr;
            }

            #pragma omp critical
            {
                for (int32_t j = 0; j < n; ++j) {
                    c_col_l1[j] += loc_ccol[j];
                    d_col_l1[j] += loc_dcol[j];
                }
                d_frob2 += loc_df2;
            }
        }

        double c1 = 0.0, cinf = 0.0, d1 = 0.0, dinf = 0.0;
        for (int32_t i = 0; i < n; ++i) {
            cinf = std::max(cinf, c_row_l1[i]);
            c1 = std::max(c1, c_col_l1[i]);
            dinf = std::max(dinf, d_row_l1[i]);
            d1 = std::max(d1, d_col_l1[i]);
        }
        double bound_direct = std::sqrt(c1 * cinf);
        double bound_pert = exact_eta + std::min(std::sqrt(d_frob2), std::sqrt(d1 * dinf));
        qs.c_tilde_norm_bound = std::min(bound_direct, bound_pert);
        qs.s_tilde_norm_bound = exact_eta + 1.0; // S_tilde is skew-symmetric so L_tilde is still >= I!
        return qs;
    }

    void matvec_CS_quantized_int8(double lambda,
                                  const std::vector<double>& inv_sqrt_s,
                                  const QuantizedStats& qs,
                                  const double* V,
                                  double* CV,
                                  double* SV,
                                  int32_t K) const {
        static constexpr int32_t BI = 32;
        static constexpr int32_t BJ = 64;
        const int32_t n = N;
        const int32_t dp = Dp;
        const double* P = P_soa.data();
        const double* Om = Omega_soa.data();
        const double* Ph = Phi.data();
        const double* L2 = Length2.data();
        const double* uv = u.data();
        const double* isq = inv_sqrt_s.data();
        const double* cs = qs.c_scale.data();
        const double* ss = qs.s_scale.data();

        #pragma omp parallel
        {
            std::fesetround(FE_TONEAREST);
            #pragma omp for schedule(static)
            for (int32_t i0 = 0; i0 < n; i0 += BI) {
                const int32_t i1 = std::min(i0 + BI, n);
                const int32_t bi_len = i1 - i0;
                std::vector<double> acc_c(static_cast<size_t>(bi_len) * K, 0.0);
                std::vector<double> acc_s(static_cast<size_t>(bi_len) * K, 0.0);
                alignas(64) double c_row[BJ];
                alignas(64) double s_row[BJ];

                double pi_buf[BI][32], omi_buf[BI][32];
                double phi_buf[BI], l2i_buf[BI], isqi_buf[BI], sci_buf[BI], inv_sci_buf[BI], ssi_buf[BI], inv_ssi_buf[BI];
                for (int32_t bi = 0; bi < bi_len; ++bi) {
                    const int32_t i = i0 + bi;
                    for (int32_t d = 0; d < dp; ++d) {
                        pi_buf[bi][d] = P[static_cast<size_t>(d) * n + i];
                        omi_buf[bi][d] = Om[static_cast<size_t>(d) * n + i];
                    }
                    phi_buf[bi] = Ph[i];
                    l2i_buf[bi] = L2[i];
                    isqi_buf[bi] = isq[i];
                    sci_buf[bi] = cs[i];
                    inv_sci_buf[bi] = (cs[i] > 0.0) ? (1.0 / cs[i]) : 0.0;
                    ssi_buf[bi] = ss[i];
                    inv_ssi_buf[bi] = (ss[i] > 0.0) ? (1.0 / ss[i]) : 0.0;
                }

                alignas(64) double pj_soa[32][BJ], omj_soa[32][BJ];
                alignas(64) double phj_buf[BJ], l2j_buf[BJ], isqj_buf[BJ], ssj_buf[BJ], inv_ssj_buf[BJ];

                for (int32_t j0 = 0; j0 < n; j0 += BJ) {
                    const int32_t j1 = std::min(j0 + BJ, n);
                    const int32_t bj_len = j1 - j0;
                    for (int32_t d = 0; d < dp; ++d) {
                        const double* pd = P + static_cast<size_t>(d) * n + j0;
                        const double* od = Om + static_cast<size_t>(d) * n + j0;
                        for (int32_t bj = 0; bj < bj_len; ++bj) {
                            pj_soa[d][bj] = pd[bj];
                            omj_soa[d][bj] = od[bj];
                        }
                    }
                    for (int32_t bj = 0; bj < bj_len; ++bj) {
                        const int32_t j = j0 + bj;
                        phj_buf[bj] = Ph[j];
                        l2j_buf[bj] = L2[j];
                        isqj_buf[bj] = isq[j];
                        ssj_buf[bj] = ss[j];
                        inv_ssj_buf[bj] = (ss[j] > 0.0) ? (1.0 / ss[j]) : 0.0;
                    }

                    for (int32_t bi = 0; bi < bi_len; ++bi) {
                        const int32_t i = i0 + bi;
                        const double* pi = pi_buf[bi];
                        const double* omi = omi_buf[bi];
                        const double ph_i = phi_buf[bi];
                        const double l2_i = l2i_buf[bi];
                        const double isq_i = isqi_buf[bi];
                        const double sci = sci_buf[bi];
                        const double inv_sci = inv_sci_buf[bi];
                        const double ssi = ssi_buf[bi];
                        const double inv_ssi = inv_ssi_buf[bi];

                        int32_t bj = 0;
#if defined(__AVX2__)
                        {
                            const __m256d v_l2i = _mm256_set1_pd(l2_i);
                            const __m256d v_phi = _mm256_set1_pd(ph_i);
                            const __m256d v_isqi = _mm256_set1_pd(isq_i);
                            const __m256d v_lam = _mm256_set1_pd(lambda);
                            const __m256d v_half = _mm256_set1_pd(0.5);
                            const __m256d v_one = _mm256_set1_pd(1.0);
                            const __m256d v_zero = _mm256_setzero_pd();
                            const __m256d v_neg60 = _mm256_set1_pd(-60.0);
                            const __m256d v_sci = _mm256_set1_pd(sci);
                            const __m256d v_inv_sci = _mm256_set1_pd(inv_sci);
                            const __m256d v_ssi = _mm256_set1_pd(ssi);
                            const __m256d v_inv_ssi = _mm256_set1_pd(inv_ssi);
                            const __m256d v_lo = _mm256_set1_pd(-127.0);
                            const __m256d v_hi = _mm256_set1_pd(127.0);

                            for (; bj + 4 <= bj_len; bj += 4) {
                                __m256d dist2 = v_zero;
                                __m256d udot = v_zero;
                                for (int32_t d = 0; d < dp; ++d) {
                                    __m256d diff = _mm256_sub_pd(_mm256_load_pd(pj_soa[d] + bj), _mm256_set1_pd(pi[d]));
                                    dist2 = _mm256_fmadd_pd(diff, diff, dist2);
                                    udot = _mm256_fmadd_pd(_mm256_set1_pd(uv[d]), diff, udot);
                                }
                                __m256d inv_s = _mm256_div_pd(v_one, _mm256_add_pd(v_l2i, _mm256_load_pd(l2j_buf + bj)));
                                __m256d expo = _mm256_sub_pd(v_zero, _mm256_mul_pd(_mm256_fmadd_pd(v_lam, _mm256_mul_pd(udot, udot), dist2), inv_s));
                                if (_mm256_movemask_pd(_mm256_cmp_pd(expo, v_neg60, _CMP_LT_OQ)) == 0xF) {
                                    _mm256_store_pd(c_row + bj, v_zero);
                                    _mm256_store_pd(s_row + bj, v_zero);
                                    continue;
                                }
                                __m256d wc = v_zero, ws = v_zero;
                                for (int32_t d = 0; d < dp; ++d) {
                                    __m256d diff = _mm256_sub_pd(_mm256_load_pd(pj_soa[d] + bj), _mm256_set1_pd(pi[d]));
                                    __m256d omi_v = _mm256_set1_pd(omi[d]);
                                    __m256d omj = _mm256_load_pd(omj_soa[d] + bj);
                                    wc = _mm256_fmadd_pd(omi_v, diff, wc);
                                    ws = _mm256_fmadd_pd(_mm256_add_pd(omi_v, omj), diff, ws);
                                }
                                __m256d amp = _mm256_mul_pd(_mm256_mul_pd(avx2_exp_neg_pd(expo), v_isqi), _mm256_load_pd(isqj_buf + bj));
                                __m256d dphi = _mm256_sub_pd(v_phi, _mm256_load_pd(phj_buf + bj));
                                __m256d sc_d, cc_v, ss_v, cs_d;
                                avx2_sincos_pd(_mm256_add_pd(wc, dphi), sc_d, cc_v);
                                avx2_sincos_pd(_mm256_fmadd_pd(v_half, ws, dphi), ss_v, cs_d);
                                __m256d ce = _mm256_mul_pd(amp, cc_v);
                                __m256d se = _mm256_mul_pd(amp, ss_v);

                                __m256d cq = v_zero;
                                if (sci > 0.0) {
                                    __m256d q = _mm256_round_pd(_mm256_mul_pd(ce, v_inv_sci), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
                                    cq = _mm256_mul_pd(_mm256_min_pd(_mm256_max_pd(q, v_lo), v_hi), v_sci);
                                }
                                __m256d sq_ij = v_zero;
                                if (ssi > 0.0) {
                                    __m256d q = _mm256_round_pd(_mm256_mul_pd(se, v_inv_ssi), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
                                    sq_ij = _mm256_mul_pd(_mm256_min_pd(_mm256_max_pd(q, v_lo), v_hi), v_ssi);
                                }
                                __m256d v_ssj = _mm256_load_pd(ssj_buf + bj);
                                __m256d v_inv_ssj = _mm256_load_pd(inv_ssj_buf + bj);
                                __m256d q_ji = _mm256_round_pd(_mm256_mul_pd(_mm256_sub_pd(v_zero, se), v_inv_ssj), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
                                __m256d sq_ji = _mm256_mul_pd(_mm256_min_pd(_mm256_max_pd(q_ji, v_lo), v_hi), v_ssj);
                                __m256d s_skew = _mm256_mul_pd(v_half, _mm256_sub_pd(sq_ij, sq_ji));
                                _mm256_store_pd(c_row + bj, cq);
                                _mm256_store_pd(s_row + bj, s_skew);
                            }
                        }
#endif
                        for (; bj < bj_len; ++bj) {
                            const int32_t j = j0 + bj;
                            if (i == j) { c_row[bj] = 0.0; s_row[bj] = 0.0; continue; }
                            double dist2 = 0.0, udot = 0.0, wc = 0.0, ws = 0.0;
                            for (int32_t d = 0; d < dp; ++d) {
                                double diff = pj_soa[d][bj] - pi[d];
                                dist2 += diff * diff;
                                udot += uv[d] * diff;
                                wc += omi[d] * diff;
                                ws += (omi[d] + omj_soa[d][bj]) * diff;
                            }
                            const double inv_scale = 1.0 / (l2_i + l2j_buf[bj]);
                            const double expo = -(dist2 + lambda * udot * udot) * inv_scale;
                            if (expo < -60.0) { c_row[bj] = 0.0; s_row[bj] = 0.0; continue; }
                            const double amp = std::exp(expo) * isq_i * isqj_buf[bj];
                            const double dphi = ph_i - phj_buf[bj];
                            const double c_exact = amp * std::cos(wc + dphi);
                            const double s_exact = amp * std::sin(0.5 * ws + dphi);

                            double c_q = 0.0;
                            if (sci > 0.0) c_q = std::clamp(std::nearbyint(c_exact * inv_sci), -127.0, 127.0) * sci;
                            double s_q_ij = 0.0;
                            if (ssi > 0.0) s_q_ij = std::clamp(std::nearbyint(s_exact * inv_ssi), -127.0, 127.0) * ssi;
                            double s_q_ji = 0.0;
                            if (ssj_buf[bj] > 0.0) {
                                s_q_ji = std::clamp(std::nearbyint((-s_exact) * inv_ssj_buf[bj]), -127.0, 127.0) * ssj_buf[bj];
                            }
                            c_row[bj] = c_q;
                            s_row[bj] = 0.5 * (s_q_ij - s_q_ji);
                        }
                        if (i >= j0 && i < j1) {
                            c_row[i - j0] = 0.0;
                            s_row[i - j0] = 0.0;
                        }

                        double* ac = acc_c.data() + static_cast<size_t>(bi) * K;
                        double* as = acc_s.data() + static_cast<size_t>(bi) * K;
                        for (int32_t bji = 0; bji < bj_len; ++bji) {
                            const double cv = c_row[bji];
                            const double sv = s_row[bji];
                            if (cv == 0.0 && sv == 0.0) continue;
                            const double* vj = V + static_cast<size_t>(j0 + bji) * K;
                            for (int32_t k = 0; k < K; ++k) {
                                ac[k] += cv * vj[k];
                                as[k] += sv * vj[k];
                            }
                        }
                    }
                }
                std::memcpy(CV + static_cast<size_t>(i0) * K, acc_c.data(), acc_c.size() * sizeof(double));
                std::memcpy(SV + static_cast<size_t>(i0) * K, acc_s.data(), acc_s.size() * sizeof(double));
            }
        }
    }
};

struct QueryContext {
    std::vector<double> X;         // [N * C]
    std::vector<double> G_diag;    // [N], gamma_i * g_i(X)
    double g_max = 0.0;
    double g_frob = 0.0;
    double X_frob = 0.0;
    double S_X = 1.0;
    double x_plus_b_frob = 0.0;
    std::vector<double> V_hat;     // [N * C] (populated only when need_vhat=true)
};

QueryContext build_query_context(const MediumState& M, const std::vector<float>& X_f32, bool need_vhat = true) {
    QueryContext ctx;
    const int32_t N = M.N;
    const int32_t C = M.C;
    const int32_t Dp = M.Dp;
    const size_t nc = static_cast<size_t>(N) * static_cast<size_t>(C);
    ctx.X.resize(nc);
    ctx.G_diag.resize(static_cast<size_t>(N));

    double x_sq = 0.0;
    double g_sq = 0.0;
    double g_max = 0.0;
    double xb_sq = 0.0;
    for (int32_t i = 0; i < N; ++i) {
        double row_sq = 0.0;
        const size_t base = static_cast<size_t>(i) * C;
        for (int32_t c = 0; c < C; ++c) {
            double xv = static_cast<double>(X_f32[base + c]);
            ctx.X[base + c] = xv;
            row_sq += xv * xv;
        }
        x_sq += row_sq;
        double gi = 0.25 + 0.75 * (row_sq / (static_cast<double>(C) + row_sq));
        double ci = M.Gamma[i] * gi;
        ctx.G_diag[i] = ci;
        if (ci > g_max) g_max = ci;
        g_sq += ci * ci;
        for (int32_t c = 0; c < C; ++c) {
            double v = ctx.X[base + c] + ci * M.tau * std::tanh(M.B[base + c] / M.tau);
            xb_sq += v * v;
        }
    }
    ctx.g_max = g_max;
    ctx.g_frob = std::sqrt(g_sq);
    ctx.X_frob = std::sqrt(x_sq);
    ctx.S_X = std::max(1.0, ctx.X_frob);
    ctx.x_plus_b_frob = std::sqrt(xb_sq);

    if (need_vhat) {
        // Compute V_hat = normalize(diag(r_i) X Ks), where r_i = u^T (p_i - p_bar)
        std::vector<double> r(static_cast<size_t>(N), 0.0);
        double r_mean = 0.0;
        for (int32_t i = 0; i < N; ++i) {
            double proj = 0.0;
            for (int32_t d = 0; d < Dp; ++d) {
                proj += M.u[d] * M.P_soa[static_cast<size_t>(d) * N + i];
            }
            r[i] = proj;
            r_mean += proj;
        }
        r_mean /= static_cast<double>(N);
        for (int32_t i = 0; i < N; ++i) r[i] -= r_mean;

        ctx.V_hat.assign(nc, 0.0);
        double v_sq = 0.0;
        for (int32_t i = 0; i < N; ++i) {
            const size_t base = static_cast<size_t>(i) * C;
            const double ri = r[i];
            for (int32_t c = 0; c < C; ++c) {
                double s = 0.0;
                for (int32_t k = 0; k < C; ++k) {
                    s += ctx.X[base + k] * M.Ks[static_cast<size_t>(k) * C + c];
                }
                double val = ri * s;
                ctx.V_hat[base + c] = val;
                v_sq += val * val;
            }
        }
        if (v_sq > 0.0) {
            double inv = 1.0 / std::sqrt(v_sq);
            for (double& v : ctx.V_hat) v *= inv;
        }
    }
    return ctx;
}

double eval_feedback(const QueryContext& ctx, const std::vector<double>& Z,
                     double lambda_0, double kappa) {
    if (kappa <= 0.0) return lambda_0;
    double dot = 0.0;
    const size_t nc = Z.size();
    for (size_t i = 0; i < nc; ++i) {
        dot += ctx.V_hat[i] * (Z[i] - ctx.X[i]);
    }
    double val = lambda_0 + kappa * (std::abs(dot) / ctx.S_X);
    return std::min(1.0, val);
}

// Compute residual R = Z + sigma * (SZ) Ks - X - G * tau * tanh((CZ) W^T + B / tau)
// Also optionally compute sech2_out = sech^2(((CZ) W^T + B) / tau)
double eval_residual_from_CS(const MediumState& M,
                             const QueryContext& ctx,
                             const double* Z,
                             const double* CZ,
                             const double* SZ,
                             double* R_out,
                             double* sech2_out) {
    const int32_t N = M.N;
    const int32_t C = M.C;
    const double sigma = M.sigma;
    const double tau = M.tau;
    const double inv_tau = 1.0 / tau;
    const double* W = M.W.data();
    const double* Ks = M.Ks.data();
    const double* B = M.B.data();
    const double* G = ctx.G_diag.data();
    const double* X = ctx.X.data();

    double rsq = 0.0;
    #pragma omp parallel for schedule(static) reduction(+:rsq)
    for (int32_t i = 0; i < N; ++i) {
        const size_t base = static_cast<size_t>(i) * C;
        const double gi = G[i];
        const double* cz_i = CZ + base;
        const double* sz_i = SZ + base;
        for (int32_t c = 0; c < C; ++c) {
            double cz_wt = 0.0;
            const double* wc = W + static_cast<size_t>(c) * C;
            for (int32_t k = 0; k < C; ++k) cz_wt += cz_i[k] * wc[k];
            double sz_ks = 0.0;
            for (int32_t k = 0; k < C; ++k) sz_ks += sz_i[k] * Ks[static_cast<size_t>(k) * C + c];

            const double arg = (cz_wt + B[base + c]) * inv_tau;
            const double th = std::tanh(arg);
            if (sech2_out) sech2_out[base + c] = 1.0 - th * th;
            const double src = X[base + c] + gi * tau * th;
            const double rv = Z[base + c] + sigma * sz_ks - src;
            R_out[base + c] = rv;
            rsq += rv * rv;
        }
    }
    return std::sqrt(rsq);
}

// Compute Jacobian action J[V] = V + sigma * (SV) Ks - G * (sech2 * (CV W^T))
void apply_jacobian_from_CS(const MediumState& M,
                            const QueryContext& ctx,
                            const double* sech2,
                            const double* V,
                            const double* CV,
                            const double* SV,
                            double* JV) {
    const int32_t N = M.N;
    const int32_t C = M.C;
    const double sigma = M.sigma;
    const double* W = M.W.data();
    const double* Ks = M.Ks.data();
    const double* G = ctx.G_diag.data();

    #pragma omp parallel for schedule(static)
    for (int32_t i = 0; i < N; ++i) {
        const size_t base = static_cast<size_t>(i) * C;
        const double gi = G[i];
        const double* cv_i = CV + base;
        const double* sv_i = SV + base;
        for (int32_t c = 0; c < C; ++c) {
            double cv_wt = 0.0;
            const double* wc = W + static_cast<size_t>(c) * C;
            for (int32_t k = 0; k < C; ++k) cv_wt += cv_i[k] * wc[k];
            double sv_ks = 0.0;
            for (int32_t k = 0; k < C; ++k) sv_ks += sv_i[k] * Ks[static_cast<size_t>(k) * C + c];
            JV[base + c] = V[base + c] + sigma * sv_ks - gi * sech2[base + c] * cv_wt;
        }
    }
}

double vec_norm(const double* a, size_t n) {
    double s = 0.0;
    #pragma omp parallel for schedule(static) reduction(+:s)
    for (size_t i = 0; i < n; ++i) s += a[i] * a[i];
    return std::sqrt(s);
}

double vec_dot(const double* a, const double* b, size_t n) {
    double s = 0.0;
    #pragma omp parallel for schedule(static) reduction(+:s)
    for (size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

double vec_diff_norm(const double* a, const double* b, size_t n) {
    double s = 0.0;
    #pragma omp parallel for schedule(static) reduction(+:s)
    for (size_t i = 0; i < n; ++i) {
        double d = a[i] - b[i];
        s += d * d;
    }
    return std::sqrt(s);
}

// Compute allowed Krylov dimension m and batch size q_chunk strictly inside §5.1 vector budget:
// Accounts for exact live vectors in solve_fixed_batch (q==1 uses zero-copy m+9; q>1 uses q*(m+14)).
void plan_batch_and_krylov(int32_t N, int32_t C, int32_t avail_q,
                           uint64_t mem_budget_bytes,
                           int32_t& q_chunk_out, int32_t& m_out) {
    const uint64_t vec_bytes = static_cast<uint64_t>(N) * static_cast<uint64_t>(C) * sizeof(double);
    const uint64_t total_vecs = mem_budget_bytes / std::max<uint64_t>(1, vec_bytes);
    const int32_t target_m = 16;
    for (int32_t q = std::min(avail_q, 8); q >= 2; --q) {
        uint64_t per_q = total_vecs / static_cast<uint64_t>(q);
        // Must satisfy BOTH §5.1 (2m+4) precheck AND actual batch footprint (m+14)
        if (per_q >= 28) {
            int32_t m_spec = static_cast<int32_t>((per_q - 4) / 2);
            int32_t m_real = static_cast<int32_t>(per_q - 14);
            int32_t m_use = std::min({target_m, m_spec, m_real});
            if (m_use >= 10) {
                q_chunk_out = q;
                m_out = m_use;
                return;
            }
        }
    }
    int32_t m_spec = (total_vecs > 6) ? static_cast<int32_t>((total_vecs - 4) / 2) : 4;
    int32_t m_real = (total_vecs > 11) ? static_cast<int32_t>(total_vecs - 9) : 4;
    q_chunk_out = 1;
    m_out = std::clamp(std::min(m_spec, m_real), 4, 20);
}

struct FixedSolveResult {
    std::vector<double> Z;
    double residual_norm = 0.0;
    double response_norm = 0.0;
    int32_t matvecs = 0;
    int32_t newton_iters = 0;
    bool converged = false;
};

// Solve a batch of Q_b queries sharing the EXACT SAME medium & lambda using synchronized Newton-GMRES(m)!
// Optionally uses quantized INT8 operator if qs != nullptr.
// Zero-copy low-memory path when B == 1; certifies final residual with exact libm std::exp/cos/sin when qs == nullptr.
std::vector<FixedSolveResult> solve_fixed_batch(
    const MediumState& M,
    double lambda,
    const std::vector<double>& inv_sqrt_s,
    const std::vector<const QueryContext*>& ctxs,
    const std::vector<const std::vector<double>*>& z_inits,
    const std::vector<double>& mu_list,
    double rel_res_tol,
    double rel_err_tol,
    int32_t krylov_m,
    const MediumState::QuantizedStats* qs = nullptr,
    bool certify_libm = true
) {
    const int32_t B = static_cast<int32_t>(ctxs.size());
    const int32_t N = M.N;
    const int32_t C = M.C;
    const size_t nc = static_cast<size_t>(N) * static_cast<size_t>(C);

    std::vector<FixedSolveResult> out(static_cast<size_t>(B));
    std::vector<std::vector<double>> R(B, std::vector<double>(nc));
    std::vector<std::vector<double>> sech2(B, std::vector<double>(nc));
    std::vector<double> res_norm(B, 0.0);
    std::vector<double> prev_res_norm(B, 1e300);
    std::vector<bool> done(B, false);

    for (int32_t b = 0; b < B; ++b) {
        if (z_inits[b] && z_inits[b]->size() == nc) {
            out[b].Z = *z_inits[b];
        } else {
            out[b].Z = ctxs[b]->X;
        }
    }

    // Reusable buffers to keep peak RSS strictly bounded
    std::vector<double> CV_pack(nc), SV_pack(nc), V_pack, cv_tmp, sv_tmp;

    auto batch_matvec = [&](const std::vector<int32_t>& active,
                            const std::vector<const double*>& V_ptrs,
                            bool exact_libm = false) {
        const int32_t na = static_cast<int32_t>(active.size());
        const int32_t K = na * C;
        const size_t total = static_cast<size_t>(N) * K;
        CV_pack.resize(total);
        SV_pack.resize(total);
        const double* v_in = nullptr;
        if (na == 1) {
            v_in = V_ptrs[0];
        } else {
            V_pack.resize(total);
            #pragma omp parallel for schedule(static)
            for (int32_t i = 0; i < N; ++i) {
                for (int32_t a = 0; a < na; ++a) {
                    std::memcpy(V_pack.data() + (static_cast<size_t>(i) * na + a) * C,
                                V_ptrs[a] + static_cast<size_t>(i) * C,
                                static_cast<size_t>(C) * sizeof(double));
                }
            }
            v_in = V_pack.data();
        }
        if (qs == nullptr) {
            M.matvec_CS(lambda, inv_sqrt_s, v_in, CV_pack.data(), SV_pack.data(), K, exact_libm);
        } else {
            M.matvec_CS_quantized_int8(lambda, inv_sqrt_s, *qs, v_in, CV_pack.data(), SV_pack.data(), K);
        }
        for (int32_t b : active) out[b].matvecs += 1;
    };

    auto get_unpacked = [&](int32_t na, int32_t a_idx, const double*& cv_ptr, const double*& sv_ptr) {
        if (na == 1) {
            cv_ptr = CV_pack.data();
            sv_ptr = SV_pack.data();
            return;
        }
        cv_tmp.resize(nc);
        sv_tmp.resize(nc);
        #pragma omp parallel for schedule(static)
        for (int32_t i = 0; i < N; ++i) {
            const size_t src_off = (static_cast<size_t>(i) * na + a_idx) * C;
            const size_t dst_off = static_cast<size_t>(i) * C;
            std::memcpy(cv_tmp.data() + dst_off, CV_pack.data() + src_off, static_cast<size_t>(C) * sizeof(double));
            std::memcpy(sv_tmp.data() + dst_off, SV_pack.data() + src_off, static_cast<size_t>(C) * sizeof(double));
        }
        cv_ptr = cv_tmp.data();
        sv_ptr = sv_tmp.data();
    };

    auto check_converged = [&](int32_t b) -> bool {
        const double resp = vec_diff_norm(out[b].Z.data(), ctxs[b]->X.data(), nc);
        out[b].response_norm = resp;
        out[b].residual_norm = res_norm[b];
        const double err_b = res_norm[b] / mu_list[b];
        const double resp_lb = resp - err_b;
        if (resp_lb > 0.0 && res_norm[b] <= rel_res_tol * resp_lb && err_b <= rel_err_tol * resp_lb) {
            return true;
        }
        if (res_norm[b] <= 1e-14 * std::max(1.0, ctxs[b]->X_frob)) {
            return true;
        }
        return false;
    };

    // Initial residual evaluation
    {
        std::vector<int32_t> active;
        std::vector<const double*> ptrs;
        for (int32_t b = 0; b < B; ++b) {
            active.push_back(b);
            ptrs.push_back(out[b].Z.data());
        }
        batch_matvec(active, ptrs);
        for (int32_t a = 0; a < B; ++a) {
            const double *cvp = nullptr, *svp = nullptr;
            get_unpacked(B, a, cvp, svp);
            res_norm[a] = eval_residual_from_CS(M, *ctxs[a], out[a].Z.data(),
                                                cvp, svp, R[a].data(), sech2[a].data());
            done[a] = check_converged(a);
        }
    }

    // Main Inexact Newton-GMRES(m) loop
    std::vector<std::vector<double>> dZ(B, std::vector<double>(nc, 0.0));
    std::vector<std::vector<double>> r_lin(B, std::vector<double>(nc, 0.0));
    std::vector<double> w_vec(nc, 0.0);
    // For B > 1 allocate trial buffers; for B == 1 reuse r_lin[0], w_vec, V_basis[0][0] to minimize peak RAM!
    std::vector<std::vector<double>> Z_trial(B > 1 ? B : 0, std::vector<double>(nc, 0.0));
    std::vector<std::vector<double>> R_trial(B > 1 ? B : 0, std::vector<double>(nc, 0.0));
    std::vector<std::vector<double>> sech2_trial(B > 1 ? B : 0, std::vector<double>(nc, 0.0));

    std::vector<std::vector<std::vector<double>>> V_basis(B);
    for (int32_t b = 0; b < B; ++b) {
        V_basis[b].resize(static_cast<size_t>(krylov_m) + 1);
    }

    for (int newton = 0; newton < 35; ++newton) {
        std::vector<int32_t> active;
        for (int32_t b = 0; b < B; ++b) {
            if (!done[b]) {
                active.push_back(b);
                out[b].newton_iters += 1;
            }
        }
        if (active.empty()) break;

        std::vector<double> lin_tol(B, 1e-3);
        for (int32_t b : active) {
            std::fill(dZ[b].begin(), dZ[b].end(), 0.0);
            if (newton == 0) {
                lin_tol[b] = 0.05;
            } else {
                double ratio = res_norm[b] / std::max(prev_res_norm[b], 1e-30);
                double ew = 0.5 * ratio * ratio;
                double target_frac = (rel_res_tol * std::max(1e-12, out[b].response_norm)) / std::max(res_norm[b], 1e-30);
                lin_tol[b] = std::clamp(std::min(ew, std::max(0.05 * target_frac, 1e-13)), 1e-13, 0.15);
            }
        }

        std::vector<bool> lin_done(B, false);
        for (int32_t b : active) {
            for (size_t i = 0; i < nc; ++i) r_lin[b][i] = -R[b][i];
        }

        const int32_t max_restarts = 30;
        for (int restart = 0; restart < max_restarts; ++restart) {
            std::vector<int32_t> l_active;
            for (int32_t b : active) if (!lin_done[b]) l_active.push_back(b);
            if (l_active.empty()) break;

            std::vector<std::vector<double>> H(B, std::vector<double>(static_cast<size_t>(krylov_m + 1) * krylov_m, 0.0));
            std::vector<std::vector<double>> cs(B, std::vector<double>(krylov_m, 0.0));
            std::vector<std::vector<double>> sn(B, std::vector<double>(krylov_m, 0.0));
            std::vector<std::vector<double>> g_vec(B, std::vector<double>(krylov_m + 1, 0.0));
            std::vector<int32_t> k_done(B, 0);

            for (int32_t b : l_active) {
                double bn = vec_norm(r_lin[b].data(), nc);
                if (bn <= lin_tol[b] * res_norm[b] || bn == 0.0) {
                    lin_done[b] = true;
                    continue;
                }
                V_basis[b][0].resize(nc);
                double inv_b = 1.0 / bn;
                for (size_t i = 0; i < nc; ++i) V_basis[b][0][i] = r_lin[b][i] * inv_b;
                g_vec[b][0] = bn;
            }

            for (int32_t j = 0; j < krylov_m; ++j) {
                std::vector<int32_t> step_active;
                std::vector<const double*> v_ptrs;
                for (int32_t b : l_active) {
                    if (!lin_done[b]) {
                        step_active.push_back(b);
                        v_ptrs.push_back(V_basis[b][j].data());
                    }
                }
                if (step_active.empty()) break;

                batch_matvec(step_active, v_ptrs);

                const int32_t ns = static_cast<int32_t>(step_active.size());
                for (int32_t a = 0; a < ns; ++a) {
                    const int32_t b = step_active[a];
                    const double *cvp = nullptr, *svp = nullptr;
                    get_unpacked(ns, a, cvp, svp);
                    apply_jacobian_from_CS(M, *ctxs[b], sech2[b].data(),
                                           V_basis[b][j].data(), cvp, svp, w_vec.data());

                    for (int pass = 0; pass < 2; ++pass) {
                        for (int32_t i = 0; i <= j; ++i) {
                            double hij = vec_dot(w_vec.data(), V_basis[b][i].data(), nc);
                            H[b][static_cast<size_t>(i) * krylov_m + j] += hij;
                            const double* vi = V_basis[b][i].data();
                            #pragma omp parallel for schedule(static)
                            for (size_t idx = 0; idx < nc; ++idx) w_vec[idx] -= hij * vi[idx];
                        }
                    }
                    double h_next = vec_norm(w_vec.data(), nc);
                    H[b][static_cast<size_t>(j + 1) * krylov_m + j] = h_next;
                    V_basis[b][j + 1].resize(nc);
                    if (h_next > 1e-15) {
                        double inv_h = 1.0 / h_next;
                        for (size_t idx = 0; idx < nc; ++idx) V_basis[b][j + 1][idx] = w_vec[idx] * inv_h;
                    } else {
                        std::fill(V_basis[b][j + 1].begin(), V_basis[b][j + 1].end(), 0.0);
                    }

                    for (int32_t i = 0; i < j; ++i) {
                        double h1 = H[b][static_cast<size_t>(i) * krylov_m + j];
                        double h2 = H[b][static_cast<size_t>(i + 1) * krylov_m + j];
                        H[b][static_cast<size_t>(i) * krylov_m + j]     =  cs[b][i] * h1 + sn[b][i] * h2;
                        H[b][static_cast<size_t>(i + 1) * krylov_m + j] = -sn[b][i] * h1 + cs[b][i] * h2;
                    }
                    double hjj = H[b][static_cast<size_t>(j) * krylov_m + j];
                    double hj1j = H[b][static_cast<size_t>(j + 1) * krylov_m + j];
                    double denom = std::hypot(hjj, hj1j);
                    if (denom > 0.0) {
                        cs[b][j] = hjj / denom;
                        sn[b][j] = hj1j / denom;
                    } else {
                        cs[b][j] = 1.0;
                        sn[b][j] = 0.0;
                    }
                    H[b][static_cast<size_t>(j) * krylov_m + j] = cs[b][j] * hjj + sn[b][j] * hj1j;
                    H[b][static_cast<size_t>(j + 1) * krylov_m + j] = 0.0;

                    double gj = g_vec[b][j];
                    g_vec[b][j] = cs[b][j] * gj;
                    g_vec[b][j + 1] = -sn[b][j] * gj;
                    k_done[b] = j + 1;

                    if (std::abs(g_vec[b][j + 1]) <= lin_tol[b] * res_norm[b] || h_next <= 1e-15) {
                        lin_done[b] = true;
                    }
                }
            }

            std::vector<int32_t> need_recompute;
            std::vector<const double*> dz_ptrs;
            for (int32_t b : l_active) {
                int32_t k = k_done[b];
                if (k <= 0) continue;
                std::vector<double> y(k, 0.0);
                for (int32_t i = k - 1; i >= 0; --i) {
                    double s = g_vec[b][i];
                    for (int32_t l = i + 1; l < k; ++l) {
                        s -= H[b][static_cast<size_t>(i) * krylov_m + l] * y[l];
                    }
                    double diag = H[b][static_cast<size_t>(i) * krylov_m + i];
                    y[i] = (std::abs(diag) > 1e-30) ? (s / diag) : 0.0;
                }
                for (int32_t i = 0; i < k; ++i) {
                    const double yi = y[i];
                    const double* vi = V_basis[b][i].data();
                    #pragma omp parallel for schedule(static)
                    for (size_t idx = 0; idx < nc; ++idx) dZ[b][idx] += yi * vi[idx];
                }
                if (!lin_done[b] && restart + 1 < max_restarts) {
                    need_recompute.push_back(b);
                    dz_ptrs.push_back(dZ[b].data());
                }
            }
            if (!need_recompute.empty()) {
                batch_matvec(need_recompute, dz_ptrs);
                const int32_t nr = static_cast<int32_t>(need_recompute.size());
                for (int32_t a = 0; a < nr; ++a) {
                    const int32_t b = need_recompute[a];
                    const double *cvp = nullptr, *svp = nullptr;
                    get_unpacked(nr, a, cvp, svp);
                    apply_jacobian_from_CS(M, *ctxs[b], sech2[b].data(),
                                           dZ[b].data(), cvp, svp, w_vec.data());
                    for (size_t idx = 0; idx < nc; ++idx) r_lin[b][idx] = -R[b][idx] - w_vec[idx];
                }
            }
        }

        // Armijo backtracking line search
        if (B == 1) {
            V_basis[0][0].resize(nc);
            double al = 1.0;
            for (int ls = 0; ls < 10; ++ls) {
                #pragma omp parallel for schedule(static)
                for (size_t idx = 0; idx < nc; ++idx) r_lin[0][idx] = out[0].Z[idx] + al * dZ[0][idx];
                std::vector<int32_t> one_a = {0};
                std::vector<const double*> one_p = {r_lin[0].data()};
                batch_matvec(one_a, one_p);
                double r_new = eval_residual_from_CS(M, *ctxs[0], r_lin[0].data(),
                                                     CV_pack.data(), SV_pack.data(),
                                                     w_vec.data(), V_basis[0][0].data());
                if (r_new < (1.0 - 1e-4 * al) * res_norm[0] || ls == 9) {
                    prev_res_norm[0] = res_norm[0];
                    res_norm[0] = r_new;
                    out[0].Z.swap(r_lin[0]);
                    R[0].swap(w_vec);
                    sech2[0].swap(V_basis[0][0]);
                    done[0] = check_converged(0);
                    break;
                }
                al *= 0.5;
            }
        } else {
            std::vector<double> alpha(B, 1.0);
            std::vector<bool> accepted(B, false);
            for (int ls = 0; ls < 10; ++ls) {
                std::vector<int32_t> ls_active;
                std::vector<const double*> z_ptrs;
                for (int32_t b : active) {
                    if (!accepted[b]) {
                        const double al = alpha[b];
                        #pragma omp parallel for schedule(static)
                        for (size_t idx = 0; idx < nc; ++idx) {
                            Z_trial[b][idx] = out[b].Z[idx] + al * dZ[b][idx];
                        }
                        ls_active.push_back(b);
                        z_ptrs.push_back(Z_trial[b].data());
                    }
                }
                if (ls_active.empty()) break;

                batch_matvec(ls_active, z_ptrs);
                const int32_t nls = static_cast<int32_t>(ls_active.size());
                for (int32_t a = 0; a < nls; ++a) {
                    const int32_t b = ls_active[a];
                    const double *cvp = nullptr, *svp = nullptr;
                    get_unpacked(nls, a, cvp, svp);
                    double r_new = eval_residual_from_CS(M, *ctxs[b], Z_trial[b].data(),
                                                         cvp, svp,
                                                         R_trial[b].data(), sech2_trial[b].data());
                    if (r_new < (1.0 - 1e-4 * alpha[b]) * res_norm[b] || ls == 9) {
                        prev_res_norm[b] = res_norm[b];
                        res_norm[b] = r_new;
                        out[b].Z.swap(Z_trial[b]);
                        R[b].swap(R_trial[b]);
                        sech2[b].swap(sech2_trial[b]);
                        accepted[b] = true;
                        done[b] = check_converged(b);
                    } else {
                        alpha[b] *= 0.5;
                    }
                }
            }
        }
    }

    // Final exact IEEE libm (std::exp/cos/sin) residual certification when requested on exact operator
    if (qs == nullptr && certify_libm) {
        std::vector<int32_t> all_b;
        std::vector<const double*> all_p;
        for (int32_t b = 0; b < B; ++b) {
            all_b.push_back(b);
            all_p.push_back(out[b].Z.data());
        }
        batch_matvec(all_b, all_p, /*exact_libm=*/true);
        for (int32_t a = 0; a < B; ++a) {
            const double *cvp = nullptr, *svp = nullptr;
            get_unpacked(B, a, cvp, svp);
            res_norm[a] = eval_residual_from_CS(M, *ctxs[a], out[a].Z.data(),
                                                cvp, svp, R[a].data(), nullptr);
        }
    }

    for (int32_t b = 0; b < B; ++b) {
        out[b].residual_norm = res_norm[b];
        out[b].response_norm = vec_diff_norm(out[b].Z.data(), ctxs[b]->X.data(), nc);
        out[b].converged = check_converged(b);
    }
    return out;
}

struct ClosedCertConstants {
    double eta_0 = 0.0;
    double max_t0 = 0.0;
    int32_t argmax_t0 = 0;
    double max_b = 0.0;
    double D = 0.0;
    double mu = 0.0;
    double R_bound = 0.0;
    double L_Z = 0.0;
    double c = 0.0;
    std::vector<double> s_base;
    std::vector<double> inv_sqrt_s_base;
};

ClosedCertConstants compute_cert_constants(const MediumState& M,
                                           const QueryContext& ctx,
                                           double lambda_0,
                                           double kappa,
                                           bool exact_libm = false) {
    ClosedCertConstants cc;
    M.compute_degrees(lambda_0, cc.s_base, cc.inv_sqrt_s_base,
                      cc.eta_0, cc.max_t0, cc.argmax_t0, cc.max_b, exact_libm);
    // Apply strict upper-bound margin (1 + 1e-12) to guard FP64 summation & Jacobi rounding
    constexpr double kSaf = 1.0 + 1e-12;
    const double eta_ub = std::min(1.0 - 1e-15, cc.eta_0 * kSaf);
    const double max_t_ub = cc.max_t0 * kSaf;
    const double norm_w_ub = M.norm_W * kSaf;
    const double norm_ks_ub = M.norm_Ks * kSaf;

    cc.D = (1.0 + eta_ub) * max_t_ub;
    const double gw = ctx.g_max * norm_w_ub;
    const double sk = M.sigma * norm_ks_ub;
    cc.mu = 1.0 - gw * eta_ub;
    if (cc.mu <= 0.0) {
        throw std::runtime_error("Non-positive strong monotonicity constant mu");
    }
    double r1 = ctx.X_frob + M.tau * std::sqrt(static_cast<double>(M.C)) * ctx.g_frob;
    double r2 = ctx.x_plus_b_frob / cc.mu;
    cc.R_bound = std::min(r1, r2) * kSaf;
    cc.L_Z = cc.D * cc.R_bound * (sk + gw) / cc.mu;
    cc.c = kappa * cc.L_Z / ctx.S_X;
    return cc;
}

// Strict certified fixed-lambda auxiliary solve (retries tighter tolerance if needed)
FixedSolveResult solve_fixed_certified_aux(
    const MediumState& M,
    double lambda,
    const std::vector<double>& inv_sqrt_s,
    const QueryContext& ctx,
    const std::vector<double>* z_init,
    double mu,
    int32_t krylov_m,
    double& err_bound_out,
    double cert_res_tol = 1e-11,
    double cert_err_tol = 1e-10
) {
    const double tols[2] = {std::min(cert_res_tol * 0.1, 1e-8), 1e-14};
    std::vector<double> cur_Z;
    if (z_init && !z_init->empty()) cur_Z = *z_init;
    FixedSolveResult best;
    for (int att = 0; att < 2; ++att) {
        std::vector<const QueryContext*> cv = {&ctx};
        std::vector<const std::vector<double>*> zv = {cur_Z.empty() ? nullptr : &cur_Z};
        std::vector<double> mv = {mu};
        auto res = solve_fixed_batch(M, lambda, inv_sqrt_s, cv, zv, mv, tols[att], tols[att] * 10.0, krylov_m);
        best = std::move(res[0]);
        err_bound_out = best.residual_norm / mu;
        double resp_lb = best.response_norm - err_bound_out;
        if (resp_lb > 0.0 && best.residual_norm <= cert_res_tol * resp_lb && err_bound_out <= cert_err_tol * resp_lb) {
            return best;
        }
        cur_Z = best.Z;
    }
    throw std::runtime_error("Auxiliary gate oracle solve failed residual/error certificate");
}

// Solve a single closed-loop query (§7.3 sign-certified Illinois + bisection fallback)
void solve_closed_loop_single(const MediumState& M,
                              const QueryContext& ctx,
                              double lambda_0,
                              double kappa,
                              uint64_t mem_budget_bytes,
                              bool strict_contraction,
                              std::vector<double>& Z_out,
                              QueryCert& cert_out,
                              std::vector<double>* opened_Z_out = nullptr,
                              double* opened_err_bound_out = nullptr,
                              double cert_res_tol = 1e-11,
                              double cert_err_tol = 1e-10) {
    ClosedCertConstants cc = compute_cert_constants(M, ctx, lambda_0, kappa);
    if (strict_contraction && kappa > 0.0 && cc.c > 0.95) {
        std::ostringstream oss;
        oss << "Closed-loop contraction check failed: c=" << cc.c << " > 0.95 (D=" << cc.D
            << ", mu=" << cc.mu << ", L_Z=" << cc.L_Z << ")";
        throw std::runtime_error(oss.str());
    }

    int32_t dummy_q = 1, krylov_m = 12;
    plan_batch_and_krylov(M.N, M.C, 1, mem_budget_bytes, dummy_q, krylov_m);

    cert_out = QueryCert{};
    cert_out.contraction_c = cc.c;
    cert_out.mu = cc.mu;
    cert_out.L_Z = cc.L_Z;
    cert_out.eta_0 = cc.eta_0;
    cert_out.D_bound = cc.D;

    // Fast path: open-loop (kappa == 0) or lambda_0 == 1.0
    if (kappa <= 0.0 || lambda_0 >= 1.0) {
        double eb = 0.0;
        auto res0 = solve_fixed_certified_aux(
            M, lambda_0, cc.inv_sqrt_s_base, ctx, nullptr, cc.mu, krylov_m, eb, cert_res_tol, cert_err_tol);
        Z_out = std::move(res0.Z);
        if (opened_Z_out) *opened_Z_out = Z_out;
        if (opened_err_bound_out) *opened_err_bound_out = eb;
        cert_out.lambda_star = lambda_0;
        cert_out.residual_norm = res0.residual_norm;
        cert_out.error_bound = eb;
        cert_out.response_norm = res0.response_norm;
        cert_out.outer_evals = 1;
        cert_out.inner_solves = 1;
        cert_out.matvecs = res0.matvecs;
        return;
    }

    struct EvalPoint {
        double lambda = 0.0;
        double h = 0.0;
        double res = 0.0;
        double err_bound = 0.0;
        double resp = 0.0;
        bool certified = false;
        std::vector<double> Z;
    };

    double lower = lambda_0;
    double upper = 1.0;

    std::vector<double> warm_Z;
    auto evaluate = [&](double lam, bool reuse_base_deg, bool need_exact_open) -> EvalPoint {
        cert_out.outer_evals += 1;
        std::vector<double> s_cur, isq_cur;
        if (reuse_base_deg && lam == lambda_0) {
            isq_cur = cc.inv_sqrt_s_base;
        } else {
            double e_tmp = 0.0, t_tmp = 0.0, b_tmp = 0.0;
            int32_t idx_tmp = 0;
            M.compute_degrees(lam, s_cur, isq_cur, e_tmp, t_tmp, idx_tmp, b_tmp);
        }

        std::vector<double> cur_Z = warm_Z;
        // Fast sign-only inexact pass when bracket is still wide (never skips exact libm on final root or opened_Z_out!)
        const double bracket_w = std::max(0.0, upper - lower);
        if (!need_exact_open && bracket_w > 1e-4) {
            cert_out.inner_solves += 1;
            const double fast_tol = std::clamp(2e-4 * bracket_w, std::min(cert_res_tol * 0.1, 1e-10), 2e-5);
            std::vector<const QueryContext*> c_vec = {&ctx};
            std::vector<const std::vector<double>*> z_vec = {cur_Z.empty() ? nullptr : &cur_Z};
            std::vector<double> m_vec = {cc.mu};
            auto res = solve_fixed_batch(M, lam, isq_cur, c_vec, z_vec, m_vec,
                                         fast_tol, fast_tol * 10.0, krylov_m, nullptr, /*certify_libm=*/false);
            cert_out.matvecs += res[0].matvecs;
            cur_Z = std::move(res[0].Z);

            // Add conservative 1e-11 * resp cushion for SIMD-vs-libm difference when checking sign only
            const double r_pad = res[0].residual_norm + 1e-11 * std::max(1.0, res[0].response_norm);
            const double fz = eval_feedback(ctx, cur_Z, lambda_0, kappa);
            const double h = lam - fz;
            const double dh_pad = kappa * r_pad / (ctx.S_X * cc.mu);
            const double e_lam = (std::abs(h) + dh_pad) / (1.0 - cc.c);
            const double e_z = r_pad / cc.mu + cc.L_Z * e_lam;
            const double resp_lb = res[0].response_norm - e_z;
            const bool near_root = (resp_lb > 0.0 && e_z <= 10.0 * cert_err_tol * resp_lb);
            if (!near_root && std::abs(h) > 4.0 * dh_pad) {
                warm_Z = cur_Z;
                EvalPoint ep;
                ep.lambda = lam;
                ep.h = h;
                ep.res = r_pad;
                ep.err_bound = e_z;
                ep.resp = res[0].response_norm;
                ep.certified = false;
                ep.Z = std::move(cur_Z);
                return ep;
            }
        }

        const double tols[3] = {std::min(cert_res_tol * 0.1, 1e-8), std::min(cert_res_tol * 0.01, 1e-12), 1e-14};
        for (int attempt = 0; attempt < 3; ++attempt) {
            cert_out.inner_solves += 1;
            std::vector<const QueryContext*> c_vec = {&ctx};
            std::vector<const std::vector<double>*> z_vec = {cur_Z.empty() ? nullptr : &cur_Z};
            std::vector<double> m_vec = {cc.mu};
            auto res = solve_fixed_batch(M, lam, isq_cur, c_vec, z_vec, m_vec,
                                         tols[attempt], tols[attempt] * 10.0, krylov_m, nullptr, /*certify_libm=*/true);
            cert_out.matvecs += res[0].matvecs;
            cur_Z = std::move(res[0].Z);

            const double r = res[0].residual_norm;
            const double fz = eval_feedback(ctx, cur_Z, lambda_0, kappa);
            const double h = lam - fz;
            const double dh = kappa * r / (ctx.S_X * cc.mu);
            const double e_lam = (std::abs(h) + dh) / (1.0 - cc.c);
            const double e_z = r / cc.mu + cc.L_Z * e_lam;
            const double resp_lb = res[0].response_norm - e_z;
            const bool cert = (resp_lb > 0.0 && r <= cert_res_tol * resp_lb && e_z <= cert_err_tol * resp_lb);

            if (cert || std::abs(h) > dh) {
                warm_Z = cur_Z;
                EvalPoint ep;
                ep.lambda = lam;
                ep.h = h;
                ep.res = r;
                ep.err_bound = e_z;
                ep.resp = res[0].response_norm;
                ep.certified = cert;
                ep.Z = std::move(cur_Z);
                return ep;
            }
        }
        throw std::runtime_error("Closed-loop inner solve failed to certify sign or solution");
    };

    EvalPoint ep_low = evaluate(lower, true, opened_Z_out != nullptr);
    if (opened_Z_out) *opened_Z_out = ep_low.Z;
    if (opened_err_bound_out) *opened_err_bound_out = ep_low.res / cc.mu;
    if (ep_low.certified) {
        Z_out = std::move(ep_low.Z);
        cert_out.lambda_star = ep_low.lambda;
        cert_out.residual_norm = ep_low.res;
        cert_out.error_bound = ep_low.err_bound;
        cert_out.response_norm = ep_low.resp;
        return;
    }
    double low_val = ep_low.h;
    ep_low.Z.clear();
    ep_low.Z.shrink_to_fit();

    EvalPoint ep_high = evaluate(upper, false, false);
    if (ep_high.certified) {
        Z_out = std::move(ep_high.Z);
        cert_out.lambda_star = ep_high.lambda;
        cert_out.residual_norm = ep_high.res;
        cert_out.error_bound = ep_high.err_bound;
        cert_out.response_norm = ep_high.resp;
        return;
    }
    double high_val = ep_high.h;
    ep_high.Z.clear();
    ep_high.Z.shrink_to_fit();

    if (!(low_val < 0.0 && high_val > 0.0)) {
        throw std::runtime_error("Closed-loop endpoints do not bracket zero");
    }

    int previous_side = 0;
    int slow_steps = 0;
    for (int iter = 0; iter < 60; ++iter) {
        const double width = upper - lower;
        double trial = lower - low_val * width / (high_val - low_val);
        if (slow_steps >= 3 || !(lower < trial && trial < upper)) {
            trial = lower + 0.5 * width;
            slow_steps = 0;
            cert_out.bisection_fallbacks += 1;
        }
        EvalPoint ep = evaluate(trial, false, false);
        if (ep.certified) {
            Z_out = std::move(ep.Z);
            cert_out.lambda_star = ep.lambda;
            cert_out.residual_norm = ep.res;
            cert_out.error_bound = ep.err_bound;
            cert_out.response_norm = ep.resp;
            return;
        }
        if (ep.h < 0.0) {
            lower = trial;
            low_val = ep.h;
            if (previous_side == -1) high_val *= 0.5;
            previous_side = -1;
        } else {
            upper = trial;
            high_val = ep.h;
            if (previous_side == 1) low_val *= 0.5;
            previous_side = 1;
        }
        slow_steps = ((upper - lower) > 0.75 * width) ? (slow_steps + 1) : 0;
    }
    throw std::runtime_error("Closed-loop bracketed root-finder did not converge within 60 outer steps");
}

std::string json_escape(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out.push_back(static_cast<char>(c));
    }
    return out;
}

// Parse simple integer list from tiny meta json/txt file (format: one key=value per line or cancel_indices file)
std::vector<int32_t> load_index_list(const std::string& path) {
    std::vector<int32_t> out;
    if (path.empty()) return out;
    std::ifstream is(path);
    int32_t v = 0;
    while (is >> v) out.push_back(v);
    return out;
}

} // namespace

int main(int argc, char** argv) {
    std::fesetround(FE_TONEAREST);
    std::string mode;
    std::string scenario_path;
    std::string ref_path;
    std::string out_path;
    std::string report_path;
    std::string cancel_indices_path;
    int32_t num_threads = 8;
    uint64_t mem_budget_mb = 384;
    double r_min = 0.20;
    bool allow_uncontracted = false;
    bool pin_cores = true;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--solve") mode = "solve";
        else if (a == "--verify-gates") mode = "verify";
        else if (a == "--cert-gain") mode = "cert_gain";
        else if (a == "--scenario" && i + 1 < argc) scenario_path = argv[++i];
        else if (a == "--ref" && i + 1 < argc) ref_path = argv[++i];
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
        else if (a == "--report" && i + 1 < argc) report_path = argv[++i];
        else if (a == "--cancel-indices" && i + 1 < argc) cancel_indices_path = argv[++i];
        else if (a == "--threads" && i + 1 < argc) num_threads = std::stoi(argv[++i]);
        else if (a == "--mem-budget-mb" && i + 1 < argc) mem_budget_mb = std::stoull(argv[++i]);
        else if (a == "--r-min" && i + 1 < argc) r_min = std::stod(argv[++i]);
        else if (a == "--allow-uncontracted") allow_uncontracted = true;
        else if (a == "--no-pin") pin_cores = false;
    }

    if (mode.empty() || scenario_path.empty()) {
        std::cerr << "Usage:\n"
                  << "  oracle_fp64 --solve --scenario <bin> --out <ref.bin> [--report <json>] [--threads 8] [--mem-budget-mb 384]\n"
                  << "  oracle_fp64 --verify-gates --scenario <bin> --ref <ref.bin> --out <gates.json> [--cancel-indices <txt>] [--r-min 0.20]\n";
        return 2;
    }

    apply_host_friendly_scheduling(num_threads, pin_cores);

#ifdef _OPENMP
    omp_set_dynamic(0);
    omp_set_num_threads(num_threads);
#endif

    const uint64_t mem_budget_bytes = mem_budget_mb * 1024ull * 1024ull;

    try {
        ScenarioData scen = load_scenario(scenario_path);
        MediumState M;
        M.init_from_scenario(scen);
        // Release redundant FP32 copies of medium arrays right after loading into FP64 MediumState
        {
            std::vector<float>().swap(scen.P);
            std::vector<float>().swap(scen.Omega);
            std::vector<float>().swap(scen.Phi);
            std::vector<float>().swap(scen.Length);
            std::vector<float>().swap(scen.Gamma);
            std::vector<float>().swap(scen.Ks);
            std::vector<float>().swap(scen.W);
            std::vector<float>().swap(scen.B);
            std::vector<float>().swap(scen.EnvelopeAxis);
        }
        const size_t nc = static_cast<size_t>(scen.N) * static_cast<size_t>(scen.C);

        auto release_query_data = [](QueryData& qd) {
            std::vector<int32_t>().swap(qd.node);
            std::vector<float>().swap(qd.P);
            std::vector<float>().swap(qd.Omega);
            std::vector<float>().swap(qd.Phi);
            std::vector<float>().swap(qd.Length);
            std::vector<float>().swap(qd.X);
        };

        auto write_cert_record = [](std::ostream& os, const QueryCert& c) {
            write_pod(os, c.lambda_star);
            write_pod(os, c.contraction_c);
            write_pod(os, c.mu);
            write_pod(os, c.L_Z);
            write_pod(os, c.residual_norm);
            write_pod(os, c.error_bound);
            write_pod(os, c.response_norm);
            write_pod(os, c.eta_0);
            write_pod(os, c.D_bound);
            write_pod(os, c.outer_evals);
            write_pod(os, c.inner_solves);
            write_pod(os, c.bisection_fallbacks);
            write_pod(os, c.matvecs);
        };

        if (mode == "cert_gain") {
            // Fast exact FP64 certification of max_i t_i(lambda_0), mu, L_Z, S_X, and safe gain c<=0.93
            // for every query (considering both pre-patch and post-patch media when patch_count > 0).
            std::ostringstream js;
            js << std::setprecision(10) << "{\"status\":\"ok\",\"N\":" << scen.N << ",\"queries\":[";
            for (int32_t q = 0; q < scen.Q; ++q) {
                if (q > 0) js << ",";
                QueryData& qd = scen.queries[static_cast<size_t>(q)];
                MediumState M_pre = M;
                if (qd.patch_count > 0) M.apply_patch(qd);
                const double lam0 = static_cast<double>(qd.stretch_base);
                QueryContext ctx_post = build_query_context(M, qd.X, false);
                ClosedCertConstants cc_post = compute_cert_constants(M, ctx_post, lam0, 1.0);
                double lz_max = cc_post.L_Z;
                double d_max = cc_post.D;
                double mu_min = cc_post.mu;
                double max_b = cc_post.max_b;
                double max_t = cc_post.max_t0;
                int32_t argmax_t = cc_post.argmax_t0;
                if (qd.patch_count > 0) {
                    QueryContext ctx_pre = build_query_context(M_pre, qd.X, false);
                    ClosedCertConstants cc_pre = compute_cert_constants(M_pre, ctx_pre, lam0, 1.0);
                    lz_max = std::max(lz_max, cc_pre.L_Z);
                    d_max = std::max(d_max, cc_pre.D);
                    mu_min = std::min(mu_min, cc_pre.mu);
                    max_b = std::max(max_b, cc_pre.max_b);
                    if (cc_pre.max_t0 > max_t) {
                        max_t = cc_pre.max_t0;
                        argmax_t = cc_pre.argmax_t0;
                    }
                }
                release_query_data(qd);
                double safe_gain = (lz_max > 0.0) ? (0.93 * ctx_post.S_X / lz_max) : 0.0;
                js << "{\"q\":" << q
                   << ",\"S_X\":" << ctx_post.S_X
                   << ",\"L_Z_max\":" << lz_max
                   << ",\"D_max\":" << d_max
                   << ",\"mu_min\":" << mu_min
                   << ",\"max_t0\":" << max_t
                   << ",\"argmax_t0\":" << argmax_t
                   << ",\"max_b\":" << max_b
                   << ",\"safe_gain\":" << safe_gain << "}";
            }
            js << "],\"peak_mem_mb\":" << get_peak_mem_mb() << "}\n";
            if (!out_path.empty()) {
                std::ofstream os(out_path, std::ios::trunc);
                os << js.str();
            }
            std::cout << js.str();
            return 0;
        }

        if (mode == "solve") {
            if (out_path.empty()) throw std::runtime_error("--out is required for --solve");
            auto t0 = std::chrono::steady_clock::now();

            // Stream Z_star directly to out_path (0 MiB retained for past queries' Z_star!)
            std::fstream ofs(out_path, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
            if (!ofs) {
                throw std::runtime_error("Failed to create reference file: " + out_path);
            }
            ofs.write(kRefMagic, 8);
            uint32_t version = 1u;
            write_pod(ofs, version);
            write_pod(ofs, scen.N);
            write_pod(ofs, scen.C);
            write_pod(ofs, scen.Q);
            const std::streampos certs_pos = ofs.tellp();
            std::vector<QueryCert> certs(static_cast<size_t>(scen.Q));
            for (int32_t i = 0; i < scen.Q; ++i) {
                write_cert_record(ofs, certs[static_cast<size_t>(i)]);
            }

            int32_t q = 0;
            while (q < scen.Q) {
                QueryData& qd = scen.queries[static_cast<size_t>(q)];
                if (qd.patch_count > 0) M.apply_patch(qd);

                // Check if we can batch consecutive fixed/open-loop queries sharing exact medium & stretch_base
                if (qd.feedback_gain == 0.0f) {
                    const double lam = static_cast<double>(qd.stretch_base);
                    int32_t run_end = q + 1;
                    while (run_end < scen.Q &&
                           scen.queries[static_cast<size_t>(run_end)].patch_count == 0 &&
                           scen.queries[static_cast<size_t>(run_end)].feedback_gain == 0.0f &&
                           scen.queries[static_cast<size_t>(run_end)].stretch_base == qd.stretch_base) {
                        ++run_end;
                    }
                    const int32_t run_len = run_end - q;
                    int32_t q_chunk = 1, krylov_m = 12;
                    plan_batch_and_krylov(M.N, M.C, run_len, mem_budget_bytes, q_chunk, krylov_m);

                    std::vector<double> s_vec, isq_vec;
                    double eta = 0.0, max_t = 0.0, max_b = 0.0;
                    int32_t argmax_t = 0;
                    M.compute_degrees(lam, s_vec, isq_vec, eta, max_t, argmax_t, max_b);
                    const double D_val = (1.0 + eta) * max_t;

                    for (int32_t pos = q; pos < run_end; pos += q_chunk) {
                        const int32_t sub_end = std::min(pos + q_chunk, run_end);
                        const int32_t B = sub_end - pos;
                        std::vector<QueryContext> ctx_objs(static_cast<size_t>(B));
                        std::vector<const QueryContext*> c_ptrs(static_cast<size_t>(B));
                        std::vector<const std::vector<double>*> z_ptrs(static_cast<size_t>(B), nullptr);
                        std::vector<double> mu_vec(static_cast<size_t>(B));
                        for (int32_t b = 0; b < B; ++b) {
                            ctx_objs[b] = build_query_context(M, scen.queries[static_cast<size_t>(pos + b)].X, false);
                            c_ptrs[b] = &ctx_objs[b];
                            mu_vec[b] = 1.0 - ctx_objs[b].g_max * M.norm_W * eta;
                        }
                        auto solved = solve_fixed_batch(M, lam, isq_vec, c_ptrs, z_ptrs, mu_vec,
                                                        1e-12, 1e-11, krylov_m);
                        for (int32_t b = 0; b < B; ++b) {
                            const int32_t qi = pos + b;
                            // Retry single-query tighter tolerance if batch marginally missed certificate
                            double eb = solved[b].residual_norm / mu_vec[b];
                            double resp_lb = solved[b].response_norm - eb;
                            if (!(resp_lb > 0.0 && solved[b].residual_norm <= 1e-11 * resp_lb &&
                                  eb <= 1e-10 * resp_lb)) {
                                solved[b] = solve_fixed_certified_aux(
                                    M, lam, isq_vec, ctx_objs[b], &solved[b].Z, mu_vec[b], krylov_m, eb);
                                resp_lb = solved[b].response_norm - eb;
                            }
                            write_vec(ofs, solved[b].Z);
                            QueryCert qc{};
                            qc.lambda_star = lam;
                            qc.contraction_c = 0.0;
                            qc.mu = mu_vec[b];
                            qc.L_Z = 0.0;
                            qc.residual_norm = solved[b].residual_norm;
                            qc.error_bound = eb;
                            qc.response_norm = solved[b].response_norm;
                            qc.eta_0 = eta;
                            qc.D_bound = D_val;
                            qc.outer_evals = 1;
                            qc.inner_solves = 1;
                            qc.matvecs = solved[b].matvecs;
                            certs[static_cast<size_t>(qi)] = qc;
                            release_query_data(scen.queries[static_cast<size_t>(qi)]);
                        }
                    }
                    q = run_end;
                } else {
                    QueryContext ctx = build_query_context(M, qd.X, true);
                    std::vector<double> z_sol;
                    QueryCert qc{};
                    solve_closed_loop_single(M, ctx,
                                             static_cast<double>(qd.stretch_base),
                                             static_cast<double>(qd.feedback_gain),
                                             mem_budget_bytes, !allow_uncontracted,
                                             z_sol, qc);
                    write_vec(ofs, z_sol);
                    certs[static_cast<size_t>(q)] = qc;
                    release_query_data(qd);
                    ++q;
                }
            }

            ofs.seekp(certs_pos);
            for (int32_t i = 0; i < scen.Q; ++i) {
                write_cert_record(ofs, certs[static_cast<size_t>(i)]);
            }
            ofs.flush();
            if (!ofs) {
                throw std::runtime_error("Failed finalizing streamed reference file: " + out_path);
            }
            ofs.close();
            double elapsed_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

            std::ostringstream js;
            js << std::setprecision(10)
               << "{\"status\":\"ok\",\"N\":" << scen.N << ",\"Dp\":" << scen.Dp
               << ",\"C\":" << scen.C << ",\"Q\":" << scen.Q
               << ",\"elapsed_s\":" << elapsed_s
               << ",\"peak_mem_mb\":" << get_peak_mem_mb()
               << ",\"norm_Ks\":" << M.norm_Ks << ",\"norm_W\":" << M.norm_W
               << ",\"certs\":[";
            for (int32_t i = 0; i < scen.Q; ++i) {
                if (i > 0) js << ",";
                const auto& c = certs[static_cast<size_t>(i)];
                js << "{\"q\":" << i
                   << ",\"lambda_star\":" << c.lambda_star
                   << ",\"contraction_c\":" << c.contraction_c
                   << ",\"mu\":" << c.mu
                   << ",\"L_Z\":" << c.L_Z
                   << ",\"residual_norm\":" << c.residual_norm
                   << ",\"error_bound\":" << c.error_bound
                   << ",\"response_norm\":" << c.response_norm
                   << ",\"eta_0\":" << c.eta_0
                   << ",\"D_bound\":" << c.D_bound
                   << ",\"outer_evals\":" << c.outer_evals
                   << ",\"inner_solves\":" << c.inner_solves
                   << ",\"bisection_fallbacks\":" << c.bisection_fallbacks
                   << ",\"matvecs\":" << c.matvecs << "}";
            }
            js << "]}\n";
            if (!report_path.empty()) {
                std::ofstream ro(report_path, std::ios::trunc);
                ro << js.str();
            }
            std::cout << js.str();
            return 0;
        }

        if (mode == "verify") {
            if (ref_path.empty()) throw std::runtime_error("--ref is required for --verify-gates");
            // Stream reference file query-by-query instead of loading Q*N*C*8 into RAM!
            std::ifstream ref_is(ref_path, std::ios::binary);
            if (!ref_is) throw std::runtime_error("Failed to open reference file: " + ref_path);
            char magic[8];
            if (!ref_is.read(magic, 8) || std::memcmp(magic, kRefMagic, 8) != 0) {
                throw std::runtime_error("Invalid reference file magic: " + ref_path);
            }
            uint32_t ref_ver = 0;
            int32_t ref_N = 0, ref_C = 0, ref_Q = 0;
            read_pod(ref_is, ref_ver);
            read_pod(ref_is, ref_N);
            read_pod(ref_is, ref_C);
            read_pod(ref_is, ref_Q);
            if (ref_ver != 1u || ref_N != scen.N || ref_C != scen.C || ref_Q != scen.Q) {
                throw std::runtime_error("Reference dimensions or version mismatch");
            }
            std::vector<QueryCert> ref_certs(static_cast<size_t>(scen.Q));
            for (int32_t i = 0; i < scen.Q; ++i) {
                QueryCert& c = ref_certs[static_cast<size_t>(i)];
                read_pod(ref_is, c.lambda_star);
                read_pod(ref_is, c.contraction_c);
                read_pod(ref_is, c.mu);
                read_pod(ref_is, c.L_Z);
                read_pod(ref_is, c.residual_norm);
                read_pod(ref_is, c.error_bound);
                read_pod(ref_is, c.response_norm);
                read_pod(ref_is, c.eta_0);
                read_pod(ref_is, c.D_bound);
                read_pod(ref_is, c.outer_evals);
                read_pod(ref_is, c.inner_solves);
                read_pod(ref_is, c.bisection_fallbacks);
                read_pod(ref_is, c.matvecs);
            }
            std::vector<double> z_star_buf(nc);

            std::vector<int32_t> cancel_idx = load_index_list(cancel_indices_path);
            const double tol = static_cast<double>(scen.tol);

            int32_t dummy_q = 1, krylov_m = 12;
            plan_batch_and_krylov(M.N, M.C, 1, mem_budget_bytes, dummy_q, krylov_m);

            bool all_resp_ok = true;
            double min_resp_ratio = 1e9;
            int32_t patch_count_queries = 0;
            int32_t patch_pass_queries = 0;
            double min_patch_stale_ratio = 1e9;

            int32_t open_stretch_queries = 0;
            int32_t open_stretch_pass = 0;
            double min_open_stale_ratio = 1e9;

            int32_t closed_queries = 0;
            int32_t closed_interior_pass = 0;
            int32_t closed_frozen_pass = 0;
            int32_t closed_once_pass = 0;
            double max_closed_c = 0.0;
            double max_once_ratio = 0.0;

            int32_t interact_queries = 0;
            int32_t interact_pass = 0;
            double max_interact_ratio = 0.0;

            bool has_cancel = !cancel_idx.empty();
            bool cancel_kappa_ok = !has_cancel;
            bool cancel_disp_ok = !has_cancel;
            bool cancel_int8_ok = !has_cancel;
            bool cancel_joint_ok = !has_cancel;
            double best_cancel_median = 0.0;
            double best_int8_err_ratio = 0.0;
            double best_disp_to_src = 1e9;

            std::vector<std::string> q_logs;

            for (int32_t q = 0; q < scen.Q; ++q) {
                QueryData& qd = scen.queries[static_cast<size_t>(q)];
                read_vec(ref_is, z_star_buf, nc);
                const double* z_star = z_star_buf.data();
                const QueryCert& cert = ref_certs[static_cast<size_t>(q)];

                MediumState M_pre = M;
                if (qd.patch_count > 0) M.apply_patch(qd);

                const bool need_vh = (qd.feedback_gain > 0.0f);
                QueryContext ctx_post = build_query_context(M, qd.X, need_vh);

                const double z_norm = vec_norm(z_star, nc);
                const double resp_norm = vec_diff_norm(z_star, ctx_post.X.data(), nc);
                const double resp_lb_num = std::max(0.0, resp_norm - cert.error_bound);
                const double resp_ub_den = resp_norm + cert.error_bound + 1e-12;
                const double resp_ratio_lb = (z_norm + cert.error_bound > 0.0)
                    ? (resp_lb_num / (z_norm + cert.error_bound)) : 0.0;
                min_resp_ratio = std::min(min_resp_ratio, resp_ratio_lb);
                if (resp_ratio_lb < r_min || resp_lb_num <= 0.0) all_resp_ok = false;

                std::ostringstream ql;
                ql << std::setprecision(8) << "{\"q\":" << q
                   << ",\"resp_ratio\":" << resp_ratio_lb
                   << ",\"patch_count\":" << qd.patch_count
                   << ",\"stretch_base\":" << qd.stretch_base
                   << ",\"feedback_gain\":" << qd.feedback_gain
                   << ",\"lambda_star\":" << cert.lambda_star
                   << ",\"contraction_c\":" << cert.contraction_c;

                // Gate 1: Local update stale check (and Gate 4 interaction if feedback_gain > 0)
                std::vector<double> cached_z10;
                double cached_e10 = 0.0;
                if (qd.patch_count > 0) {
                    patch_count_queries += 1;
                    QueryContext ctx_pre = build_query_context(M_pre, qd.X, need_vh);
                    std::vector<double> z_pre, z_pre_open;
                    QueryCert c_pre{};
                    double e_z00 = 0.0;
                    solve_closed_loop_single(M_pre, ctx_pre,
                                             static_cast<double>(qd.stretch_base),
                                             static_cast<double>(qd.feedback_gain),
                                             mem_budget_bytes, !allow_uncontracted,
                                             z_pre, c_pre, &z_pre_open, &e_z00,
                                             1e-8, 1e-7);
                    double stale_lb = std::max(0.0, vec_diff_norm(z_pre.data(), z_star, nc) - c_pre.error_bound - cert.error_bound);
                    double stale_ratio = (stale_lb / resp_ub_den) / tol;
                    min_patch_stale_ratio = std::min(min_patch_stale_ratio, stale_ratio);
                    if (stale_ratio >= 4.0) patch_pass_queries += 1;
                    ql << ",\"patch_stale_over_tol\":" << stale_ratio;

                    if (qd.feedback_gain > 0.0f) {
                        interact_queries += 1;
                        max_closed_c = std::max(max_closed_c, c_pre.contraction_c);
                        // Z_10: post-patch, frozen at lambda_0 (reused in Gate 3 below!)
                        ClosedCertConstants cc_post = compute_cert_constants(
                            M, ctx_post, static_cast<double>(qd.stretch_base), 0.0);
                        auto r10 = solve_fixed_certified_aux(
                            M, static_cast<double>(qd.stretch_base),
                            cc_post.inv_sqrt_s_base, ctx_post, &z_star_buf, cc_post.mu, krylov_m, cached_e10,
                            1e-8, 1e-7);
                        cached_z10 = std::move(r10.Z);
                        // Certified conservative lower bound on ||Z11 - Z10 - Z01 + Z00||_F / (||Z11 - X||_F + 1e-12)
                        double inter_sq = 0.0;
                        for (size_t i = 0; i < nc; ++i) {
                            double v = z_star[i] - cached_z10[i] - z_pre[i] + z_pre_open[i];
                            inter_sq += v * v;
                        }
                        double inter_lb = std::max(0.0, std::sqrt(inter_sq) - cert.error_bound - cached_e10 - c_pre.error_bound - e_z00);
                        double inter_ratio = (inter_lb / resp_ub_den) / tol;
                        max_interact_ratio = std::max(max_interact_ratio, inter_ratio);
                        if (inter_ratio >= 1.0) interact_pass += 1;
                        ql << ",\"pre_patch_c\":" << c_pre.contraction_c
                           << ",\"interaction_over_tol\":" << inter_ratio;
                    }
                }

                // Gate 2: Open-loop stretch stale check
                if (q > 0 && qd.feedback_gain == 0.0f &&
                    qd.stretch_base != scen.queries[static_cast<size_t>(q - 1)].stretch_base) {
                    open_stretch_queries += 1;
                    double prev_lam = static_cast<double>(scen.queries[static_cast<size_t>(q - 1)].stretch_base);
                    ClosedCertConstants cc_prev = compute_cert_constants(M, ctx_post, prev_lam, 0.0);
                    double e_stale = 0.0;
                    auto r_stale = solve_fixed_certified_aux(
                        M, prev_lam, cc_prev.inv_sqrt_s_base, ctx_post, &z_star_buf, cc_prev.mu, krylov_m, e_stale,
                        1e-8, 1e-7);
                    double open_lb = std::max(0.0, vec_diff_norm(r_stale.Z.data(), z_star, nc) - e_stale - cert.error_bound);
                    double stale_ratio = (open_lb / resp_ub_den) / tol;
                    min_open_stale_ratio = std::min(min_open_stale_ratio, stale_ratio);
                    if (stale_ratio >= 4.0) open_stretch_pass += 1;
                    ql << ",\"open_stale_over_tol\":" << stale_ratio;
                }

                // Gate 3: Closed-loop interior + frozen + once-feedback checks
                if (qd.feedback_gain > 0.0f) {
                    closed_queries += 1;
                    max_closed_c = std::max(max_closed_c, cert.contraction_c);
                    const double lam0 = static_cast<double>(qd.stretch_base);
                    const double kap = static_cast<double>(qd.feedback_gain);
                    // Certified lambda error bound from residual and feedback error
                    const double f_zstar = eval_feedback(ctx_post, z_star_buf, lam0, kap);
                    const double e_lam = (std::abs(cert.lambda_star - f_zstar) + kap * cert.residual_norm / (ctx_post.S_X * cert.mu)) /
                                         std::max(1e-12, 1.0 - cert.contraction_c);
                    bool interior = (cert.lambda_star - e_lam > lam0) && (cert.lambda_star + e_lam < 1.0);
                    if (interior) closed_interior_pass += 1;

                    // Frozen at lambda_0 (reuse cached_z10 if already computed in Gate 1)
                    std::vector<double> z_frozen;
                    double e_frozen = 0.0;
                    if (!cached_z10.empty()) {
                        z_frozen = std::move(cached_z10);
                        e_frozen = cached_e10;
                    } else {
                        ClosedCertConstants cc0 = compute_cert_constants(M, ctx_post, lam0, kap);
                        auto r0 = solve_fixed_certified_aux(
                            M, lam0, cc0.inv_sqrt_s_base, ctx_post, &z_star_buf, cc0.mu, krylov_m, e_frozen,
                            1e-8, 1e-7);
                        z_frozen = std::move(r0.Z);
                    }
                    double frozen_lb = std::max(0.0, vec_diff_norm(z_frozen.data(), z_star, nc) - e_frozen - cert.error_bound);
                    double frozen_ratio = (frozen_lb / resp_ub_den) / tol;
                    if (frozen_ratio >= 4.0) closed_frozen_pass += 1;

                    // One-step feedback substitution (certify against propagated lambda_once error <= c * e_frozen)
                    double lam_once = eval_feedback(ctx_post, z_frozen, lam0, kap);
                    ClosedCertConstants cc1 = compute_cert_constants(M, ctx_post, lam_once, kap);
                    double e_r1 = 0.0;
                    auto r1 = solve_fixed_certified_aux(
                        M, lam_once, cc1.inv_sqrt_s_base, ctx_post, &z_star_buf, cc1.mu, krylov_m, e_r1,
                        1e-8, 1e-7);
                    double once_lb = std::max(
                        0.0,
                        vec_diff_norm(r1.Z.data(), z_star, nc) - e_r1 - cert.error_bound - cert.contraction_c * e_frozen
                    );
                    double once_ratio = (once_lb / resp_ub_den) / tol;
                    max_once_ratio = std::max(max_once_ratio, once_ratio);
                    if (once_ratio > 1.0) closed_once_pass += 1;

                    ql << ",\"interior_ok\":" << (interior ? "true" : "false")
                       << ",\"frozen_over_tol\":" << frozen_ratio
                       << ",\"once_over_tol\":" << once_ratio;
                }

                // R6 Cancellation & INT8 control check on query 0 (and patched queries if not yet jointly certified)
                if (has_cancel && !cancel_joint_ok && (q == 0 || qd.patch_count > 0)) {
                    const double lam = cert.lambda_star;
                    std::vector<double> s_v, isq_v;
                    double eta_v = 0.0, mt = 0.0, mb = 0.0;
                    int32_t at = 0;
                    M.compute_degrees(lam, s_v, isq_v, eta_v, mt, at, mb);

                    // Compute Y = Z* W^T
                    std::vector<double> Y(nc, 0.0);
                    #pragma omp parallel for schedule(static)
                    for (int32_t i = 0; i < M.N; ++i) {
                        const size_t base = static_cast<size_t>(i) * M.C;
                        for (int32_t c = 0; c < M.C; ++c) {
                            double s = 0.0;
                            const double* wc = M.W.data() + static_cast<size_t>(c) * M.C;
                            for (int32_t k = 0; k < M.C; ++k) s += z_star[base + k] * wc[k];
                            Y[base + c] = s;
                        }
                    }

                    // Compute exact kappa_cancel_i on cancel_idx AND background dispersive vs source Frobenius norm
                    // Vectorized 4-wide AVX2 over j with exact underflow skip for fast verification even at N=40960!
                    std::vector<double> kappas(cancel_idx.size(), 0.0);
                    double disp_sq = 0.0;
                    double src_sq = 0.0;

                    #pragma omp parallel for schedule(static) reduction(+:disp_sq,src_sq)
                    for (size_t ii = 0; ii < cancel_idx.size(); ++ii) {
                        const int32_t i = cancel_idx[ii];
                        double pi[32], omi[32];
                        for (int32_t d = 0; d < M.Dp; ++d) {
                            pi[d] = M.P_soa[static_cast<size_t>(d) * M.N + i];
                            omi[d] = M.Omega_soa[static_cast<size_t>(d) * M.N + i];
                        }
                        const double ph_i = M.Phi[i];
                        const double l2_i = M.Length2[i];
                        const double isq_i = isq_v[i];

                        std::vector<double> cy_sum(static_cast<size_t>(M.C), 0.0);
                        std::vector<double> abs_cy_sum(static_cast<size_t>(M.C), 0.0);
                        std::vector<double> sz_sum(static_cast<size_t>(M.C), 0.0);

                        int32_t j = 0;
#if defined(__AVX2__) && defined(__FMA__)
                        const __m256d vlam = _mm256_set1_pd(lam);
                        const __m256d vl2_i = _mm256_set1_pd(l2_i);
                        const __m256d vph_i = _mm256_set1_pd(ph_i);
                        const __m256d visq_i = _mm256_set1_pd(isq_i);
                        const __m256d vhalf = _mm256_set1_pd(0.5);
                        const __m256d vone = _mm256_set1_pd(1.0);
                        const __m256d vzero = _mm256_setzero_pd();
                        const __m256d vneg60 = _mm256_set1_pd(-60.0);
                        for (; j + 4 <= M.N; j += 4) {
                            __m256d dist2 = vzero;
                            __m256d udot = vzero;
                            for (int32_t d = 0; d < M.Dp; ++d) {
                                const double* pcol = M.P_soa.data() + static_cast<size_t>(d) * M.N + j;
                                __m256d diff = _mm256_sub_pd(_mm256_loadu_pd(pcol), _mm256_set1_pd(pi[d]));
                                dist2 = _mm256_fmadd_pd(diff, diff, dist2);
                                udot = _mm256_fmadd_pd(_mm256_set1_pd(M.u[d]), diff, udot);
                            }
                            __m256d inv_s = _mm256_div_pd(vone, _mm256_add_pd(vl2_i, _mm256_loadu_pd(M.Length2.data() + j)));
                            __m256d arg = _mm256_sub_pd(vzero, _mm256_mul_pd(_mm256_fmadd_pd(vlam, _mm256_mul_pd(udot, udot), dist2), inv_s));
                            if (_mm256_movemask_pd(_mm256_cmp_pd(arg, vneg60, _CMP_LT_OQ)) == 0xF) continue;
                            __m256d wc = vzero;
                            __m256d ws = vzero;
                            for (int32_t d = 0; d < M.Dp; ++d) {
                                const double* pcol = M.P_soa.data() + static_cast<size_t>(d) * M.N + j;
                                const double* ocol = M.Omega_soa.data() + static_cast<size_t>(d) * M.N + j;
                                __m256d diff = _mm256_sub_pd(_mm256_loadu_pd(pcol), _mm256_set1_pd(pi[d]));
                                __m256d vomi = _mm256_set1_pd(omi[d]);
                                wc = _mm256_fmadd_pd(vomi, diff, wc);
                                ws = _mm256_fmadd_pd(_mm256_add_pd(vomi, _mm256_loadu_pd(ocol)), diff, ws);
                            }
                            __m256d amp = _mm256_mul_pd(avx2_exp_neg_pd(arg), _mm256_mul_pd(visq_i, _mm256_loadu_pd(isq_v.data() + j)));
                            __m256d dphi = _mm256_sub_pd(vph_i, _mm256_loadu_pd(M.Phi.data() + j));
                            __m256d s_tmp, c_val, s_val, c_tmp;
                            avx2_sincos_pd(_mm256_add_pd(wc, dphi), s_tmp, c_val);
                            avx2_sincos_pd(_mm256_fmadd_pd(vhalf, ws, dphi), s_val, c_tmp);
                            alignas(32) double cij_a[4], sij_a[4];
                            _mm256_store_pd(cij_a, _mm256_mul_pd(amp, c_val));
                            _mm256_store_pd(sij_a, _mm256_mul_pd(amp, s_val));
                            for (int lane = 0; lane < 4; ++lane) {
                                const int32_t jj = j + lane;
                                if (jj == i) continue;
                                const double cij = cij_a[lane];
                                const double sij = sij_a[lane];
                                if (cij == 0.0 && sij == 0.0) continue;
                                const double acij = std::abs(cij);
                                const size_t jbase = static_cast<size_t>(jj) * M.C;
                                for (int32_t c = 0; c < M.C; ++c) {
                                    const double yjc = Y[jbase + c];
                                    cy_sum[c] += cij * yjc;
                                    abs_cy_sum[c] += acij * std::abs(yjc);
                                    sz_sum[c] += sij * z_star[jbase + c];
                                }
                            }
                        }
#endif
                        for (; j < M.N; ++j) {
                            if (i == j) continue;
                            double dist2 = 0.0, udot = 0.0, wc = 0.0, ws = 0.0;
                            for (int32_t d = 0; d < M.Dp; ++d) {
                                double diff = M.P_soa[static_cast<size_t>(d) * M.N + j] - pi[d];
                                dist2 += diff * diff;
                                udot += M.u[d] * diff;
                                wc += omi[d] * diff;
                                ws += (omi[d] + M.Omega_soa[static_cast<size_t>(d) * M.N + j]) * diff;
                            }
                            const double inv_scale = 1.0 / (l2_i + M.Length2[j]);
                            const double expo = -(dist2 + lam * udot * udot) * inv_scale;
                            if (expo < -60.0) continue;
                            const double amp = std::exp(expo) * isq_i * isq_v[j];
                            const double dphi = ph_i - M.Phi[j];
                            const double cij = amp * std::cos(wc + dphi);
                            const double sij = amp * std::sin(0.5 * ws + dphi);
                            const double acij = std::abs(cij);
                            const size_t jbase = static_cast<size_t>(j) * M.C;
                            for (int32_t c = 0; c < M.C; ++c) {
                                const double yjc = Y[jbase + c];
                                cy_sum[c] += cij * yjc;
                                abs_cy_sum[c] += acij * std::abs(yjc);
                                sz_sum[c] += sij * z_star[jbase + c];
                            }
                        }

                        double num2 = 0.0, den2 = 0.0;
                        const double gi = ctx_post.G_diag[i];
                        const size_t ibase = static_cast<size_t>(i) * M.C;
                        for (int32_t c = 0; c < M.C; ++c) {
                            num2 += abs_cy_sum[c] * abs_cy_sum[c];
                            den2 += cy_sum[c] * cy_sum[c];
                            double src_v = gi * M.tau * std::tanh((cy_sum[c] + M.B[ibase + c]) / M.tau);
                            src_sq += src_v * src_v;
                            double sz_ks = 0.0;
                            for (int32_t k = 0; k < M.C; ++k) sz_ks += sz_sum[k] * M.Ks[static_cast<size_t>(k) * M.C + c];
                            double dv = M.sigma * sz_ks;
                            disp_sq += dv * dv;
                        }
                        kappas[ii] = std::sqrt(num2) / (std::sqrt(den2) + 1e-12);
                    }

                    std::sort(kappas.begin(), kappas.end());
                    double med_k = kappas.empty() ? 0.0 : kappas[kappas.size() / 2];
                    double disp_to_src = std::sqrt(disp_sq) / (std::sqrt(src_sq) + 1e-12);
                    best_cancel_median = std::max(best_cancel_median, med_k);
                    best_disp_to_src = std::min(best_disp_to_src, disp_to_src);

                    // INT8 control solve
                    auto qs = M.prepare_quantized_int8(lam, isq_v, eta_v);
                    double rho_q = ctx_post.g_max * M.norm_W * qs.c_tilde_norm_bound;
                    double int8_err_ratio = 0.0;
                    bool int8_cert_ok = false;
                    if (rho_q < 1.0) {
                        double mu_q = 1.0 - rho_q;
                        std::vector<const QueryContext*> cv = {&ctx_post};
                        std::vector<const std::vector<double>*> zv = {nullptr};
                        std::vector<double> mv = {mu_q};
                        auto rq = solve_fixed_batch(M, lam, isq_v, cv, zv, mv,
                                                    1e-9, 1e-8, krylov_m, &qs);
                        if (rq[0].converged) {
                            double q_err_bound = rq[0].residual_norm / mu_q;
                            // Conservative lower bound on true quantized error accounting for both solver certs
                            double rel_err_lb = std::max(0.0, vec_diff_norm(rq[0].Z.data(), z_star, nc) - q_err_bound - cert.error_bound) / resp_ub_den;
                            int8_err_ratio = rel_err_lb / tol;
                            int8_cert_ok = (int8_err_ratio > 2.0);
                        }
                    }
                    if (med_k >= 10.0 && med_k <= 40.0) cancel_kappa_ok = true;
                    if (disp_to_src <= 1.0) cancel_disp_ok = true;
                    if (int8_cert_ok) cancel_int8_ok = true;
                    if (med_k >= 10.0 && med_k <= 40.0 && disp_to_src <= 1.0 && int8_cert_ok) {
                        cancel_joint_ok = true;
                    }
                    best_int8_err_ratio = std::max(best_int8_err_ratio, int8_err_ratio);

                    ql << ",\"cancel_median\":" << med_k
                       << ",\"bg_disp_to_src\":" << disp_to_src
                       << ",\"int8_rho_bound\":" << rho_q
                       << ",\"int8_err_lb_over_tol\":" << int8_err_ratio;
                }

                release_query_data(qd);
                ql << "}";
                q_logs.push_back(ql.str());
            }

            bool passed_all = all_resp_ok;
            // Enforce both observed query gates AND scenario flags commitments
            if ((scen.flags & 1u) != 0u && patch_count_queries == 0) passed_all = false;
            if (patch_count_queries > 0 && patch_pass_queries < patch_count_queries) passed_all = false;
            const int32_t req_open = std::min<int32_t>(3, std::max<int32_t>(0, scen.Q - 1));
            if ((scen.flags & 2u) != 0u && (open_stretch_queries < req_open || open_stretch_pass < req_open)) passed_all = false;
            if (open_stretch_queries >= 3 && open_stretch_pass < 3) passed_all = false;
            if ((scen.flags & 4u) != 0u && closed_queries == 0) passed_all = false;
            if (closed_queries > 0) {
                int req_int = std::min(3, closed_queries);
                if (max_closed_c > 0.95) passed_all = false;
                if (closed_interior_pass < req_int) passed_all = false;
                if (closed_frozen_pass < req_int) passed_all = false;
                if (closed_once_pass < 1) passed_all = false;
            }
            if (((scen.flags & 5u) == 5u) && (interact_queries == 0 || interact_pass < 1)) passed_all = false;
            if (interact_queries > 0 && interact_pass < 1) passed_all = false;
            if (has_cancel && !cancel_joint_ok) passed_all = false;

            std::ostringstream js;
            js << std::setprecision(10)
               << "{\"passed\":" << (passed_all ? "true" : "false")
               << ",\"peak_mem_mb\":" << get_peak_mem_mb()
               << ",\"all_resp_ok\":" << (all_resp_ok ? "true" : "false")
               << ",\"min_resp_ratio\":" << min_resp_ratio
               << ",\"patch_queries\":" << patch_count_queries
               << ",\"patch_pass\":" << patch_pass_queries
               << ",\"min_patch_stale_over_tol\":" << (patch_count_queries ? min_patch_stale_ratio : 0.0)
               << ",\"open_stretch_queries\":" << open_stretch_queries
               << ",\"open_stretch_pass\":" << open_stretch_pass
               << ",\"min_open_stale_over_tol\":" << (open_stretch_queries ? min_open_stale_ratio : 0.0)
               << ",\"closed_queries\":" << closed_queries
               << ",\"closed_interior_pass\":" << closed_interior_pass
               << ",\"closed_frozen_pass\":" << closed_frozen_pass
               << ",\"closed_once_pass\":" << closed_once_pass
               << ",\"max_closed_c\":" << max_closed_c
               << ",\"max_once_over_tol\":" << max_once_ratio
               << ",\"interact_queries\":" << interact_queries
               << ",\"interact_pass\":" << interact_pass
               << ",\"max_interact_over_tol\":" << max_interact_ratio
               << ",\"has_cancel\":" << (has_cancel ? "true" : "false")
               << ",\"cancel_kappa_ok\":" << (cancel_kappa_ok ? "true" : "false")
               << ",\"cancel_disp_ok\":" << (cancel_disp_ok ? "true" : "false")
               << ",\"cancel_int8_ok\":" << (cancel_int8_ok ? "true" : "false")
               << ",\"best_cancel_median\":" << best_cancel_median
               << ",\"best_disp_to_src\":" << (has_cancel ? best_disp_to_src : 0.0)
               << ",\"best_int8_err_over_tol\":" << best_int8_err_ratio
               << ",\"queries\":[";
            for (size_t i = 0; i < q_logs.size(); ++i) {
                if (i > 0) js << ",";
                js << q_logs[i];
            }
            js << "]}\n";

            if (!out_path.empty()) {
                std::ofstream os(out_path, std::ios::trunc);
                os << js.str();
            }
            std::cout << js.str();
            return passed_all ? 0 : 3;
        }

        throw std::runtime_error("Unknown mode: " + mode);
    } catch (const std::exception& ex) {
        std::cout << "{\"status\":\"error\",\"msg\":\"" << json_escape(ex.what()) << "\"}\n";
        std::cerr << "[oracle_fp64] ERROR: " << ex.what() << "\n";
        return 1;
    }
}
