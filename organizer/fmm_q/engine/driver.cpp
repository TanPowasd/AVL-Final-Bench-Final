#include "fmm_q.hpp"
#include "protocol.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <string>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <io.h>
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {

using namespace fmm_q_proto;

struct CtrlChannel {
#ifdef _WIN32
    HANDLE h_in = INVALID_HANDLE_VALUE;
    HANDLE h_out = INVALID_HANDLE_VALUE;
#else
    int fd_in = -1;
    int fd_out = -1;
#endif

    bool read_exact(void* buf, size_t n) const {
        uint8_t* p = static_cast<uint8_t*>(buf);
        size_t got = 0;
        while (got < n) {
#ifdef _WIN32
            DWORD chunk = 0;
            DWORD to_read = static_cast<DWORD>(n - got);
            if (!ReadFile(h_in, p + got, to_read, &chunk, nullptr) || chunk == 0) {
                return false;
            }
            got += static_cast<size_t>(chunk);
#else
            ssize_t r = ::read(fd_in, p + got, n - got);
            if (r < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            if (r == 0) return false;
            got += static_cast<size_t>(r);
#endif
        }
        return true;
    }

    bool write_exact(const void* buf, size_t n) const {
        const uint8_t* p = static_cast<const uint8_t*>(buf);
        size_t sent = 0;
        while (sent < n) {
#ifdef _WIN32
            DWORD chunk = 0;
            DWORD to_write = static_cast<DWORD>(n - sent);
            if (!WriteFile(h_out, p + sent, to_write, &chunk, nullptr) || chunk == 0) {
                return false;
            }
            sent += static_cast<size_t>(chunk);
#else
            ssize_t w = ::write(fd_out, p + sent, n - sent);
            if (w < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            if (w == 0) return false;
            sent += static_cast<size_t>(w);
#endif
        }
        return true;
    }

    bool send_frame(Cmd cmd, uint32_t seq, uint32_t status = 0, uint32_t aux = 0) const {
        ControlFrame f{};
        f.magic = kFrameMagic;
        f.cmd = static_cast<uint32_t>(cmd);
        f.seq = seq;
        f.status = status;
        f.aux_u32 = aux;
        return write_exact(&f, sizeof(f));
    }

    bool recv_frame(ControlFrame& f) const {
        if (!read_exact(&f, sizeof(f))) return false;
        return f.magic == kFrameMagic;
    }
};

struct MappedShm {
    uint8_t* base = nullptr;
    size_t size = 0;
#ifdef _WIN32
    HANDLE h_file = INVALID_HANDLE_VALUE;
    HANDLE h_map = nullptr;
#else
    int fd = -1;
#endif

    bool open_existing(const std::string& path, size_t expected_size) {
        size = expected_size;
#ifdef _WIN32
        h_file = CreateFileA(
            path.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        if (h_file == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER fsz{};
        if (!GetFileSizeEx(h_file, &fsz) || static_cast<uint64_t>(fsz.QuadPart) < expected_size) {
            return false;
        }
        h_map = CreateFileMappingA(h_file, nullptr, PAGE_READWRITE, 0, 0, nullptr);
        if (!h_map) return false;
        void* p = MapViewOfFile(h_map, FILE_MAP_ALL_ACCESS, 0, 0, expected_size);
        if (!p) return false;
        base = static_cast<uint8_t*>(p);
#else
        fd = ::open(path.c_str(), O_RDWR);
        if (fd < 0) return false;
        struct stat st {};
        if (::fstat(fd, &st) != 0 || static_cast<uint64_t>(st.st_size) < expected_size) {
            return false;
        }
        void* p = ::mmap(nullptr, expected_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (p == MAP_FAILED) return false;
        base = static_cast<uint8_t*>(p);
#endif
        return (reinterpret_cast<uintptr_t>(base) % kAlign) == 0;
    }

    ~MappedShm() {
#ifdef _WIN32
        if (base) UnmapViewOfFile(base);
        if (h_map) CloseHandle(h_map);
        if (h_file != INVALID_HANDLE_VALUE) CloseHandle(h_file);
#else
        if (base) ::munmap(base, size);
        if (fd >= 0) ::close(fd);
#endif
    }
};

template <typename T>
const T* ptr_at_const(const uint8_t* base, uint64_t off) {
    return reinterpret_cast<const T*>(base + off);
}

template <typename T>
T* ptr_at_mut(uint8_t* base, uint64_t off) {
    return reinterpret_cast<T*>(base + off);
}

} // namespace

int main(int argc, char** argv) {
    // Isolate stdout immediately into diagnostic stderr stream so contestant prints never touch control channel
#ifdef _WIN32
    _dup2(_fileno(stderr), _fileno(stdout));
#else
    ::dup2(STDERR_FILENO, STDOUT_FILENO);
#endif
    std::setvbuf(stderr, nullptr, _IONBF, 0);

    std::string shm_path;
    uint64_t shm_bytes = 0;
    uint64_t ctrl_in_val = 0;
    uint64_t ctrl_out_val = 0;
    bool has_in = false;
    bool has_out = false;
    bool stdio_ctrl = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--shm" && i + 1 < argc) {
            shm_path = argv[++i];
        } else if (arg == "--shm-bytes" && i + 1 < argc) {
            shm_bytes = std::stoull(argv[++i]);
        } else if (arg == "--ctrl-in" && i + 1 < argc) {
            ctrl_in_val = std::stoull(argv[++i]);
            has_in = true;
        } else if (arg == "--ctrl-out" && i + 1 < argc) {
            ctrl_out_val = std::stoull(argv[++i]);
            has_out = true;
        } else if (arg == "--stdio-ctrl") {
            stdio_ctrl = true;
        }
    }

    CtrlChannel ctrl;
    if (stdio_ctrl) {
        std::fprintf(stderr, "[driver] --stdio-ctrl requires dedicated fd redirection before stdout dup\n");
        return 2;
    }
    if (shm_path.empty() || shm_bytes < sizeof(ShmHeader) || !has_in || !has_out) {
        std::fprintf(stderr, "[driver] missing required arguments\n");
        return 2;
    }

#ifdef _WIN32
    ctrl.h_in = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(ctrl_in_val));
    ctrl.h_out = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(ctrl_out_val));
#else
    ctrl.fd_in = static_cast<int>(ctrl_in_val);
    ctrl.fd_out = static_cast<int>(ctrl_out_val);
#endif

    MappedShm shm;
    if (!shm.open_existing(shm_path, static_cast<size_t>(shm_bytes))) {
        std::fprintf(stderr, "[driver] failed to map shared region (%s, %llu bytes)\n",
                     shm_path.c_str(), static_cast<unsigned long long>(shm_bytes));
        ctrl.send_frame(Cmd::ERR, 0, 1);
        return 3;
    }

    // Immediate startup handshake (HELLO) before any scenario data is present
    if (!ctrl.send_frame(Cmd::HELLO, 0, 0, kProtoVersion)) {
        return 4;
    }

    // Wait for PREPARE frame
    ControlFrame f{};
    if (!ctrl.recv_frame(f) || f.cmd != static_cast<uint32_t>(Cmd::PREPARE) || f.seq != 0) {
        std::fprintf(stderr, "[driver] expected PREPARE frame\n");
        ctrl.send_frame(Cmd::ERR, 0, 2);
        return 5;
    }

    std::atomic_thread_fence(std::memory_order_acquire);
    ShmHeader hdr{};
    std::memcpy(&hdr, shm.base, sizeof(ShmHeader));
    if (!validate_shm_header(hdr, shm_bytes)) {
        std::fprintf(stderr, "[driver] invalid shared memory layout/header\n");
        ctrl.send_frame(Cmd::ERR, 0, 3);
        return 6;
    }

    const int32_t N = hdr.N;
    const int32_t Dp = hdr.Dp;
    const int32_t C = hdr.C;
    const int32_t Q = hdr.Q;
    const int32_t max_patch = hdr.max_patch_count;
    const int32_t num_threads = hdr.num_threads;

#ifdef _OPENMP
    omp_set_dynamic(0);
    omp_set_num_threads(num_threads);
#endif

    fmm_q::MediumView mv{};
    mv.N = N;
    mv.Dp = Dp;
    mv.C = C;
    mv.beta = hdr.beta;
    mv.sigma = hdr.sigma;
    mv.tau = hdr.tau;
    mv.gamma_max = hdr.gamma_max;
    mv.P = ptr_at_const<float>(shm.base, hdr.off_P);
    mv.Omega = ptr_at_const<float>(shm.base, hdr.off_Omega);
    mv.Phi = ptr_at_const<float>(shm.base, hdr.off_Phi);
    mv.Length = ptr_at_const<float>(shm.base, hdr.off_Length);
    mv.Gamma = ptr_at_const<float>(shm.base, hdr.off_Gamma);
    mv.Ks = ptr_at_const<float>(shm.base, hdr.off_Ks);
    mv.W = ptr_at_const<float>(shm.base, hdr.off_W);
    mv.B = ptr_at_const<float>(shm.base, hdr.off_B);
    mv.EnvelopeAxis = ptr_at_const<float>(shm.base, hdr.off_EnvelopeAxis);

    std::unique_ptr<fmm_q::Solver> solver;
    try {
        solver = fmm_q::create_solver(mv, hdr.tol, Q, num_threads);
    } catch (const std::bad_alloc& ex) {
        std::fprintf(stderr, "[driver] create_solver bad_alloc: %s\n", ex.what());
        ctrl.send_frame(Cmd::ERR, 0, 99);
        return 99;
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "[driver] create_solver threw: %s\n", ex.what());
        ctrl.send_frame(Cmd::ERR, 0, 10);
        return 10;
    } catch (...) {
        std::fprintf(stderr, "[driver] create_solver threw unknown exception\n");
        ctrl.send_frame(Cmd::ERR, 0, 11);
        return 11;
    }

    if (!solver) {
        std::fprintf(stderr, "[driver] create_solver returned null\n");
        ctrl.send_frame(Cmd::ERR, 0, 12);
        return 12;
    }

    std::atomic_thread_fence(std::memory_order_release);
    if (!ctrl.send_frame(Cmd::PREPARED, 0, 0)) {
        return 13;
    }

    // Query loop
    for (int32_t q = 0; q < Q; ++q) {
        if (!ctrl.recv_frame(f)) {
            std::fprintf(stderr, "[driver] EOF waiting for SOLVE seq=%d\n", q);
            return 20;
        }
        if (f.cmd == static_cast<uint32_t>(Cmd::SHUTDOWN)) {
            return 0;
        }
        if (f.cmd != static_cast<uint32_t>(Cmd::SOLVE) || f.seq != static_cast<uint32_t>(q)) {
            std::fprintf(stderr, "[driver] unexpected frame cmd=%u seq=%u (expected SOLVE %d)\n", f.cmd, f.seq, q);
            ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 21);
            return 21;
        }

        const int32_t patch_count = static_cast<int32_t>(f.aux_u32);
        if (patch_count < 0 || patch_count > max_patch) {
            std::fprintf(stderr, "[driver] invalid patch_count=%d (max=%d)\n", patch_count, max_patch);
            ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 22);
            return 22;
        }

        std::atomic_thread_fence(std::memory_order_acquire);

        fmm_q::PatchView pv{};
        pv.count = patch_count;
        if (patch_count == 0) {
            pv.node = nullptr;
            pv.P = nullptr;
            pv.Omega = nullptr;
            pv.Phi = nullptr;
            pv.Length = nullptr;
        } else {
            pv.node = ptr_at_const<int32_t>(shm.base, hdr.off_patch_node);
            pv.P = ptr_at_const<float>(shm.base, hdr.off_patch_P);
            pv.Omega = ptr_at_const<float>(shm.base, hdr.off_patch_Omega);
            pv.Phi = ptr_at_const<float>(shm.base, hdr.off_patch_Phi);
            pv.Length = ptr_at_const<float>(shm.base, hdr.off_patch_Length);
            // Verify 64-byte alignment of every non-empty patch pointer
            if ((reinterpret_cast<uintptr_t>(pv.node) % kAlign) != 0 ||
                (reinterpret_cast<uintptr_t>(pv.P) % kAlign) != 0 ||
                (reinterpret_cast<uintptr_t>(pv.Omega) % kAlign) != 0 ||
                (reinterpret_cast<uintptr_t>(pv.Phi) % kAlign) != 0 ||
                (reinterpret_cast<uintptr_t>(pv.Length) % kAlign) != 0) {
                std::fprintf(stderr, "[driver] unaligned patch pointer\n");
                ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 23);
                return 23;
            }
        }

        const float* X_ptr = ptr_at_const<float>(shm.base, hdr.off_X);
        float* Z_ptr = ptr_at_mut<float>(shm.base, hdr.off_Z_out);

        try {
            solver->solve(pv, f.aux_f32_a, f.aux_f32_b, X_ptr, Z_ptr);
        } catch (const std::bad_alloc& ex) {
            std::fprintf(stderr, "[driver] solve(q=%d) bad_alloc: %s\n", q, ex.what());
            ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 99);
            return 99;
        } catch (const std::exception& ex) {
            std::fprintf(stderr, "[driver] solve(q=%d) threw: %s\n", q, ex.what());
            ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 24);
            return 24;
        } catch (...) {
            std::fprintf(stderr, "[driver] solve(q=%d) threw unknown exception\n", q);
            ctrl.send_frame(Cmd::ERR, static_cast<uint32_t>(q), 25);
            return 25;
        }

        std::atomic_thread_fence(std::memory_order_release);
        if (!ctrl.send_frame(Cmd::SOLVED, static_cast<uint32_t>(q), 0)) {
            return 26;
        }
    }

    // Wait gracefully for SHUTDOWN
    if (ctrl.recv_frame(f) && f.cmd == static_cast<uint32_t>(Cmd::SHUTDOWN)) {
        return 0;
    }
    return 0;
}
