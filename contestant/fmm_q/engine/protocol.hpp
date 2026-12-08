#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace fmm_q_proto {

static constexpr uint64_t kAlign = 64;
static constexpr uint32_t kFrameMagic = 0x464D5131u; // "FMQ1"
static constexpr uint32_t kShmMagic = 0x464D5153u;   // "FMQS"
static constexpr uint32_t kProtoVersion = 1u;

static constexpr char kScenarioMagic[8] = {'F', 'M', 'M', 'Q', 'S', 'C', 'N', '1'};
static constexpr char kRefMagic[8]      = {'F', 'M', 'M', 'Q', 'R', 'E', 'F', '1'};

enum class Cmd : uint32_t {
    HELLO    = 1,
    PREPARE  = 2,
    PREPARED = 3,
    SOLVE    = 4,
    SOLVED   = 5,
    SHUTDOWN = 6,
    ERR      = 7,
};

struct alignas(8) ControlFrame {
    uint32_t magic;
    uint32_t cmd;
    uint32_t seq;
    uint32_t status;
    uint32_t aux_u32;      // e.g. patch_count or num_threads
    uint32_t flags;
    float    aux_f32_a;    // e.g. stretch_base or tol
    float    aux_f32_b;    // e.g. feedback_gain
};
static_assert(sizeof(ControlFrame) == 32, "ControlFrame must be 32 bytes");

struct alignas(64) ShmHeader {
    uint32_t magic;
    uint32_t version;
    int32_t  N;
    int32_t  Dp;
    int32_t  C;
    int32_t  Q;
    int32_t  max_patch_count;
    int32_t  num_threads;
    float    beta;
    float    sigma;
    float    tau;
    float    gamma_max;
    float    tol;
    uint32_t flags;
    uint64_t total_bytes;

    // 64-byte aligned offsets for MediumView arrays
    uint64_t off_P;
    uint64_t off_Omega;
    uint64_t off_Phi;
    uint64_t off_Length;
    uint64_t off_Gamma;
    uint64_t off_Ks;
    uint64_t off_W;
    uint64_t off_B;
    uint64_t off_EnvelopeAxis;

    // 64-byte aligned offsets for per-query reused slots
    uint64_t off_patch_node;
    uint64_t off_patch_P;
    uint64_t off_patch_Omega;
    uint64_t off_patch_Phi;
    uint64_t off_patch_Length;
    uint64_t off_X;
    uint64_t off_Z_out;
};
static_assert(sizeof(ShmHeader) % 64 == 0, "ShmHeader must be 64-byte aligned");

inline bool checked_mul_u64(uint64_t a, uint64_t b, uint64_t& out) {
    if (a == 0 || b == 0) {
        out = 0;
        return true;
    }
    if (a > (std::numeric_limits<uint64_t>::max)() / b) {
        return false;
    }
    out = a * b;
    return true;
}

inline bool checked_add_u64(uint64_t a, uint64_t b, uint64_t& out) {
    if (a > (std::numeric_limits<uint64_t>::max)() - b) {
        return false;
    }
    out = a + b;
    return true;
}

inline bool checked_align_up_64(uint64_t v, uint64_t& out) {
    uint64_t tmp = 0;
    if (!checked_add_u64(v, kAlign - 1, tmp)) {
        return false;
    }
    out = tmp & ~(kAlign - 1);
    return true;
}

struct ShmLayout {
    uint64_t total_bytes = 0;
    uint64_t off_P = 0;
    uint64_t off_Omega = 0;
    uint64_t off_Phi = 0;
    uint64_t off_Length = 0;
    uint64_t off_Gamma = 0;
    uint64_t off_Ks = 0;
    uint64_t off_W = 0;
    uint64_t off_B = 0;
    uint64_t off_EnvelopeAxis = 0;
    uint64_t off_patch_node = 0;
    uint64_t off_patch_P = 0;
    uint64_t off_patch_Omega = 0;
    uint64_t off_patch_Phi = 0;
    uint64_t off_patch_Length = 0;
    uint64_t off_X = 0;
    uint64_t off_Z_out = 0;
};

inline bool compute_shm_layout(int32_t N, int32_t Dp, int32_t C, int32_t max_patch_count, ShmLayout& out) {
    if (N <= 0 || Dp <= 0 || C <= 0 || max_patch_count < 0 || max_patch_count > N) {
        return false;
    }
    const uint64_t uN  = static_cast<uint64_t>(N);
    const uint64_t uDp = static_cast<uint64_t>(Dp);
    const uint64_t uC  = static_cast<uint64_t>(C);
    const uint64_t uM  = static_cast<uint64_t>(max_patch_count);

    auto alloc_region = [](uint64_t& cursor, uint64_t elems, uint64_t elem_size, uint64_t& offset) -> bool {
        if (!checked_align_up_64(cursor, cursor)) return false;
        offset = cursor;
        uint64_t bytes = 0;
        if (!checked_mul_u64(elems, elem_size, bytes)) return false;
        if (bytes == 0) {
            return true;
        }
        uint64_t next = 0;
        if (!checked_add_u64(cursor, bytes, next)) return false;
        if (!checked_align_up_64(next, cursor)) return false;
        return true;
    };

    uint64_t n_dp = 0, n_c = 0, c_c = 0, m_dp = 0;
    if (!checked_mul_u64(uN, uDp, n_dp)) return false;
    if (!checked_mul_u64(uN, uC, n_c)) return false;
    if (!checked_mul_u64(uC, uC, c_c)) return false;
    if (!checked_mul_u64(uM, uDp, m_dp)) return false;

    uint64_t cursor = sizeof(ShmHeader);
    if (!alloc_region(cursor, n_dp, sizeof(float), out.off_P)) return false;
    if (!alloc_region(cursor, n_dp, sizeof(float), out.off_Omega)) return false;
    if (!alloc_region(cursor, uN,   sizeof(float), out.off_Phi)) return false;
    if (!alloc_region(cursor, uN,   sizeof(float), out.off_Length)) return false;
    if (!alloc_region(cursor, uN,   sizeof(float), out.off_Gamma)) return false;
    if (!alloc_region(cursor, c_c,  sizeof(float), out.off_Ks)) return false;
    if (!alloc_region(cursor, c_c,  sizeof(float), out.off_W)) return false;
    if (!alloc_region(cursor, n_c,  sizeof(float), out.off_B)) return false;
    if (!alloc_region(cursor, uDp,  sizeof(float), out.off_EnvelopeAxis)) return false;

    if (!alloc_region(cursor, uM,   sizeof(int32_t), out.off_patch_node)) return false;
    if (!alloc_region(cursor, m_dp, sizeof(float),   out.off_patch_P)) return false;
    if (!alloc_region(cursor, m_dp, sizeof(float),   out.off_patch_Omega)) return false;
    if (!alloc_region(cursor, uM,   sizeof(float),   out.off_patch_Phi)) return false;
    if (!alloc_region(cursor, uM,   sizeof(float),   out.off_patch_Length)) return false;

    if (!alloc_region(cursor, n_c,  sizeof(float), out.off_X)) return false;
    if (!alloc_region(cursor, n_c,  sizeof(float), out.off_Z_out)) return false;

    // Round total size up to 4096-byte page boundary
    uint64_t page_rounded = 0;
    if (!checked_add_u64(cursor, 4095u, page_rounded)) return false;
    out.total_bytes = page_rounded & ~uint64_t(4095u);
    return out.total_bytes >= cursor;
}

inline bool validate_shm_header(const ShmHeader& hdr, uint64_t mapped_bytes) {
    if (hdr.magic != kShmMagic || hdr.version != kProtoVersion) return false;
    if (hdr.N <= 0 || hdr.Dp <= 0 || hdr.C <= 0 || hdr.Q <= 0) return false;
    if (hdr.max_patch_count < 0 || hdr.max_patch_count > hdr.N) return false;
    if (hdr.num_threads <= 0 || hdr.num_threads > 256) return false;
    if (!std::isfinite(hdr.beta) || hdr.beta <= 0.0f) return false;
    if (!std::isfinite(hdr.sigma) || hdr.sigma < 0.0f) return false;
    if (!std::isfinite(hdr.tau) || hdr.tau <= 0.0f) return false;
    if (!std::isfinite(hdr.gamma_max) || hdr.gamma_max <= 0.0f || hdr.gamma_max >= 1.0f) return false;
    if (!std::isfinite(hdr.tol) || hdr.tol <= 0.0f) return false;

    ShmLayout expected;
    if (!compute_shm_layout(hdr.N, hdr.Dp, hdr.C, hdr.max_patch_count, expected)) return false;
    if (hdr.total_bytes < expected.total_bytes || mapped_bytes < hdr.total_bytes) return false;

    auto ok_off = [&](uint64_t got, uint64_t exp) -> bool {
        return got == exp && (got % kAlign == 0) && got <= mapped_bytes;
    };
    return ok_off(hdr.off_P, expected.off_P) &&
           ok_off(hdr.off_Omega, expected.off_Omega) &&
           ok_off(hdr.off_Phi, expected.off_Phi) &&
           ok_off(hdr.off_Length, expected.off_Length) &&
           ok_off(hdr.off_Gamma, expected.off_Gamma) &&
           ok_off(hdr.off_Ks, expected.off_Ks) &&
           ok_off(hdr.off_W, expected.off_W) &&
           ok_off(hdr.off_B, expected.off_B) &&
           ok_off(hdr.off_EnvelopeAxis, expected.off_EnvelopeAxis) &&
           ok_off(hdr.off_patch_node, expected.off_patch_node) &&
           ok_off(hdr.off_patch_P, expected.off_patch_P) &&
           ok_off(hdr.off_patch_Omega, expected.off_patch_Omega) &&
           ok_off(hdr.off_patch_Phi, expected.off_patch_Phi) &&
           ok_off(hdr.off_patch_Length, expected.off_patch_Length) &&
           ok_off(hdr.off_X, expected.off_X) &&
           ok_off(hdr.off_Z_out, expected.off_Z_out);
}

struct QueryData {
    float stretch_base = 0.0f;
    float feedback_gain = 0.0f;
    int32_t patch_count = 0;
    std::vector<int32_t> node;
    std::vector<float> P;
    std::vector<float> Omega;
    std::vector<float> Phi;
    std::vector<float> Length;
    std::vector<float> X;
};

struct ScenarioData {
    int32_t N = 0;
    int32_t Dp = 0;
    int32_t C = 0;
    int32_t Q = 0;
    int32_t max_patch_count = 0;
    uint32_t flags = 0;
    float beta = 0.0f;
    float sigma = 0.0f;
    float tau = 0.0f;
    float gamma_max = 0.0f;
    float tol = 0.0f;

    std::vector<float> P;
    std::vector<float> Omega;
    std::vector<float> Phi;
    std::vector<float> Length;
    std::vector<float> Gamma;
    std::vector<float> Ks;
    std::vector<float> W;
    std::vector<float> B;
    std::vector<float> EnvelopeAxis;
    std::vector<QueryData> queries;
};

struct QueryCert {
    double lambda_star = 0.0;
    double contraction_c = 0.0;
    double mu = 0.0;
    double L_Z = 0.0;
    double residual_norm = 0.0;
    double error_bound = 0.0;
    double response_norm = 0.0;
    double eta_0 = 0.0;
    double D_bound = 0.0;
    int32_t outer_evals = 0;
    int32_t inner_solves = 0;
    int32_t bisection_fallbacks = 0;
    int32_t matvecs = 0;
};

struct ReferenceData {
    int32_t N = 0;
    int32_t C = 0;
    int32_t Q = 0;
    std::vector<QueryCert> certs;
    std::vector<double> Z_star; // [Q * N * C]
};

template <typename T>
inline void read_pod(std::istream& is, T& v) {
    if (!is.read(reinterpret_cast<char*>(&v), sizeof(T))) {
        throw std::runtime_error("Unexpected EOF while reading binary file");
    }
}

template <typename T>
inline void read_vec(std::istream& is, std::vector<T>& vec, size_t count) {
    vec.resize(count);
    if (count > 0) {
        if (!is.read(reinterpret_cast<char*>(vec.data()), static_cast<std::streamsize>(count * sizeof(T)))) {
            throw std::runtime_error("Unexpected EOF while reading array from binary file");
        }
    }
}

template <typename T>
inline void write_pod(std::ostream& os, const T& v) {
    if (!os.write(reinterpret_cast<const char*>(&v), sizeof(T))) {
        throw std::runtime_error("Failed writing binary file");
    }
}

template <typename T>
inline void write_vec(std::ostream& os, const std::vector<T>& vec) {
    if (!vec.empty()) {
        if (!os.write(reinterpret_cast<const char*>(vec.data()), static_cast<std::streamsize>(vec.size() * sizeof(T)))) {
            throw std::runtime_error("Failed writing array to binary file");
        }
    }
}

inline ScenarioData load_scenario(const std::string& path) {
    std::ifstream is(path, std::ios::binary);
    if (!is) {
        throw std::runtime_error("Failed to open scenario file: " + path);
    }
    char magic[8];
    if (!is.read(magic, 8) || std::memcmp(magic, kScenarioMagic, 8) != 0) {
        throw std::runtime_error("Invalid scenario file magic: " + path);
    }
    uint32_t version = 0;
    read_pod(is, version);
    if (version != 1u) {
        throw std::runtime_error("Unsupported scenario version: " + std::to_string(version));
    }

    ScenarioData s;
    read_pod(is, s.N);
    read_pod(is, s.Dp);
    read_pod(is, s.C);
    read_pod(is, s.Q);
    read_pod(is, s.max_patch_count);
    read_pod(is, s.flags);
    read_pod(is, s.beta);
    read_pod(is, s.sigma);
    read_pod(is, s.tau);
    read_pod(is, s.gamma_max);
    read_pod(is, s.tol);

    if (s.N <= 0 || s.Dp <= 0 || s.C <= 0 || s.Q <= 0) {
        throw std::runtime_error("Invalid scenario dimensions");
    }
    const size_t n_dp = static_cast<size_t>(s.N) * static_cast<size_t>(s.Dp);
    const size_t n_c  = static_cast<size_t>(s.N) * static_cast<size_t>(s.C);
    const size_t c_c  = static_cast<size_t>(s.C) * static_cast<size_t>(s.C);

    read_vec(is, s.P, n_dp);
    read_vec(is, s.Omega, n_dp);
    read_vec(is, s.Phi, static_cast<size_t>(s.N));
    read_vec(is, s.Length, static_cast<size_t>(s.N));
    read_vec(is, s.Gamma, static_cast<size_t>(s.N));
    read_vec(is, s.Ks, c_c);
    read_vec(is, s.W, c_c);
    read_vec(is, s.B, n_c);
    read_vec(is, s.EnvelopeAxis, static_cast<size_t>(s.Dp));

    s.queries.resize(static_cast<size_t>(s.Q));
    int32_t observed_max_patch = 0;
    for (int32_t q = 0; q < s.Q; ++q) {
        QueryData& qd = s.queries[static_cast<size_t>(q)];
        read_pod(is, qd.stretch_base);
        read_pod(is, qd.feedback_gain);
        read_pod(is, qd.patch_count);
        if (qd.patch_count < 0 || qd.patch_count > s.N) {
            throw std::runtime_error("Invalid patch_count in query " + std::to_string(q));
        }
        if (qd.patch_count > observed_max_patch) {
            observed_max_patch = qd.patch_count;
        }
        const size_t m = static_cast<size_t>(qd.patch_count);
        const size_t m_dp = m * static_cast<size_t>(s.Dp);
        read_vec(is, qd.node, m);
        read_vec(is, qd.P, m_dp);
        read_vec(is, qd.Omega, m_dp);
        read_vec(is, qd.Phi, m);
        read_vec(is, qd.Length, m);
        read_vec(is, qd.X, n_c);

        // Validate strictly ascending unique node indices
        for (size_t k = 0; k < m; ++k) {
            if (qd.node[k] < 0 || qd.node[k] >= s.N) {
                throw std::runtime_error("Out-of-range patch node index");
            }
            if (k > 0 && qd.node[k] <= qd.node[k - 1]) {
                throw std::runtime_error("Non-ascending or duplicate patch node index");
            }
        }
    }
    if (s.max_patch_count < observed_max_patch) {
        s.max_patch_count = observed_max_patch;
    }
    return s;
}

inline void save_reference(const std::string& path, const ReferenceData& ref) {
    std::ofstream os(path, std::ios::binary | std::ios::trunc);
    if (!os) {
        throw std::runtime_error("Failed to create reference file: " + path);
    }
    os.write(kRefMagic, 8);
    uint32_t version = 1u;
    write_pod(os, version);
    write_pod(os, ref.N);
    write_pod(os, ref.C);
    write_pod(os, ref.Q);
    for (int32_t q = 0; q < ref.Q; ++q) {
        const QueryCert& c = ref.certs[static_cast<size_t>(q)];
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
    }
    write_vec(os, ref.Z_star);
}

inline ReferenceData load_reference(const std::string& path) {
    std::ifstream is(path, std::ios::binary);
    if (!is) {
        throw std::runtime_error("Failed to open reference file: " + path);
    }
    char magic[8];
    if (!is.read(magic, 8) || std::memcmp(magic, kRefMagic, 8) != 0) {
        throw std::runtime_error("Invalid reference file magic: " + path);
    }
    uint32_t version = 0;
    read_pod(is, version);
    if (version != 1u) {
        throw std::runtime_error("Unsupported reference version: " + std::to_string(version));
    }
    ReferenceData ref;
    read_pod(is, ref.N);
    read_pod(is, ref.C);
    read_pod(is, ref.Q);
    if (ref.N <= 0 || ref.C <= 0 || ref.Q <= 0) {
        throw std::runtime_error("Invalid reference dimensions");
    }
    ref.certs.resize(static_cast<size_t>(ref.Q));
    for (int32_t q = 0; q < ref.Q; ++q) {
        QueryCert& c = ref.certs[static_cast<size_t>(q)];
        read_pod(is, c.lambda_star);
        read_pod(is, c.contraction_c);
        read_pod(is, c.mu);
        read_pod(is, c.L_Z);
        read_pod(is, c.residual_norm);
        read_pod(is, c.error_bound);
        read_pod(is, c.response_norm);
        read_pod(is, c.eta_0);
        read_pod(is, c.D_bound);
        read_pod(is, c.outer_evals);
        read_pod(is, c.inner_solves);
        read_pod(is, c.bisection_fallbacks);
        read_pod(is, c.matvecs);
    }
    const size_t total = static_cast<size_t>(ref.Q) * static_cast<size_t>(ref.N) * static_cast<size_t>(ref.C);
    read_vec(is, ref.Z_star, total);
    return ref;
}

} // namespace fmm_q_proto
