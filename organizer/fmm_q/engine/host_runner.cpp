#include "protocol.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <set>
#include <signal.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

using namespace fmm_q_proto;
using Clock = std::chrono::steady_clock;

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    return out;
}

void pretouch_pages(void* ptr, size_t bytes) {
    volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
    for (size_t off = 0; off < bytes; off += 4096) {
        p[off] = 0;
    }
    if (bytes > 0) {
        p[bytes - 1] = 0;
    }
    std::atomic_thread_fence(std::memory_order_seq_cst);
}

struct QueryEval {
    bool passed = false;
    bool finite_ok = false;
    bool global_ok = false;
    bool p99_ok = false;
    bool max_ok = false;
    double global_rel = 0.0;
    double p99_err = 0.0;
    double max_err = 0.0;
    double response_norm = 0.0;
    double solve_ms = 0.0;
};

QueryEval eval_query_fp64(
    const float* z_pred,
    const double* z_star,
    const float* x_drive,
    int32_t N,
    int32_t C,
    double tol
) {
    QueryEval res;
    const size_t nc = static_cast<size_t>(N) * static_cast<size_t>(C);
    bool finite = true;
    for (size_t i = 0; i < nc; ++i) {
        if (!std::isfinite(z_pred[i])) {
            finite = false;
            break;
        }
    }
    res.finite_ok = finite;
    double resp_sq = 0.0;
    for (size_t i = 0; i < nc; ++i) {
        double d = z_star[i] - static_cast<double>(x_drive[i]);
        resp_sq += d * d;
    }
    res.response_norm = std::sqrt(resp_sq);
    if (!finite) {
        res.global_rel = std::numeric_limits<double>::infinity();
        res.p99_err = std::numeric_limits<double>::infinity();
        res.max_err = std::numeric_limits<double>::infinity();
        return res;
    }

    const double rms_delta = res.response_norm / std::sqrt(static_cast<double>(N));
    const double row_denom = rms_delta + 1e-12;
    const double glob_denom = res.response_norm + 1e-12;

    double diff_sq_total = 0.0;
    std::vector<double> row_errs(static_cast<size_t>(N));
    for (int32_t i = 0; i < N; ++i) {
        double rsq = 0.0;
        const size_t base = static_cast<size_t>(i) * static_cast<size_t>(C);
        for (int32_t c = 0; c < C; ++c) {
            double d = static_cast<double>(z_pred[base + c]) - z_star[base + c];
            rsq += d * d;
        }
        diff_sq_total += rsq;
        row_errs[static_cast<size_t>(i)] = std::sqrt(rsq) / row_denom;
    }

    res.global_rel = std::sqrt(diff_sq_total) / glob_denom;
    const size_t p99_idx = static_cast<size_t>(std::floor(0.99 * static_cast<double>(N - 1)));
    std::nth_element(row_errs.begin(), row_errs.begin() + p99_idx, row_errs.end());
    res.p99_err = row_errs[p99_idx];
    res.max_err = *std::max_element(row_errs.begin() + p99_idx, row_errs.end());

    res.global_ok = (res.global_rel <= tol);
    res.p99_ok = (res.p99_err <= 3.5 * tol);
    res.max_ok = (res.max_err <= 10.0 * tol);
    res.passed = res.finite_ok && res.global_ok && res.p99_ok && res.max_ok;
    return res;
}

#ifdef _WIN32
DWORD_PTR compute_physical_core_mask(int32_t num_threads, std::string& topo_note) {
    DWORD_PTR proc_mask = 0, sys_mask = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc_mask, &sys_mask) || proc_mask == 0) {
        topo_note = "affinity_query_failed";
        return 0;
    }

    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    std::vector<uint8_t> buf(len);
    std::vector<DWORD_PTR> physical_first_lps;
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
                    // Pick lowest set bit (one logical processor per physical core)
                    DWORD_PTR first_bit = gmask & (~gmask + 1);
                    physical_first_lps.push_back(first_bit);
                }
            }
            if (info->Size == 0) break;
            off += info->Size;
        }
    }

    DWORD_PTR mask = 0;
    int32_t picked = 0;
    for (DWORD_PTR bit : physical_first_lps) {
        if (picked >= num_threads) break;
        mask |= bit;
        ++picked;
    }
    // If machine has fewer physical cores than requested threads, fill from remaining proc_mask bits
    for (int bit = 0; bit < 64 && picked < num_threads; ++bit) {
        DWORD_PTR b = (DWORD_PTR(1) << bit);
        if ((proc_mask & b) && !(mask & b)) {
            mask |= b;
            ++picked;
        }
    }
    std::ostringstream oss;
    oss << "physical_cores_avail=" << physical_first_lps.size()
        << ",pinned_bits=" << picked << ",mask=0x" << std::hex << mask;
    topo_note = oss.str();
    return mask;
}
#else
std::vector<int> compute_linux_physical_cpus(int32_t num_threads, std::string& topo_note) {
    cpu_set_t cur;
    CPU_ZERO(&cur);
    std::vector<int> avail;
    if (::sched_getaffinity(0, sizeof(cur), &cur) != 0) {
        topo_note = "affinity_query_failed";
        return avail;
    }
    for (int c = 0; c < CPU_SETSIZE; ++c) {
        if (CPU_ISSET(c, &cur)) avail.push_back(c);
    }
    std::vector<int> physical_first;
    std::set<std::pair<int, int>> seen_cores;
    for (int c : avail) {
        int pkg = 0, core = c;
        std::ifstream fpkg("/sys/devices/system/cpu/cpu" + std::to_string(c) + "/topology/physical_package_id");
        std::ifstream fcore("/sys/devices/system/cpu/cpu" + std::to_string(c) + "/topology/core_id");
        if (fpkg && fcore && (fpkg >> pkg) && (fcore >> core)) {
            if (seen_cores.insert({pkg, core}).second) {
                physical_first.push_back(c);
            }
        } else {
            physical_first.push_back(c);
        }
    }
    std::vector<int> picked;
    for (int c : physical_first) {
        if (static_cast<int32_t>(picked.size()) >= num_threads) break;
        picked.push_back(c);
    }
    for (int c : avail) {
        if (static_cast<int32_t>(picked.size()) >= num_threads) break;
        if (std::find(picked.begin(), picked.end(), c) == picked.end()) {
            picked.push_back(c);
        }
    }
    std::ostringstream oss;
    oss << "physical_cores_avail=" << physical_first.size() << ",pinned_cpus=[";
    for (size_t i = 0; i < picked.size(); ++i) {
        if (i > 0) oss << ",";
        oss << picked[i];
    }
    oss << "]";
    topo_note = oss.str();
    return picked;
}

bool read_linux_proc_faults(pid_t pid, uint64_t& total_faults) {
    std::ifstream is("/proc/" + std::to_string(pid) + "/stat");
    if (!is) return false;
    std::string line;
    std::getline(is, line);
    size_t rparen = line.rfind(')');
    if (rparen == std::string::npos || rparen + 2 >= line.size()) return false;
    std::istringstream iss(line.substr(rparen + 2));
    // Fields after ')': 3=state, 4=ppid, 5=pgrp, 6=session, 7=tty, 8=tpgid, 9=flags, 10=minflt, 11=cminflt, 12=majflt
    std::string tok;
    uint64_t minflt = 0, majflt = 0;
    for (int field = 3; field <= 12; ++field) {
        if (!(iss >> tok)) return false;
        if (field == 10) minflt = std::stoull(tok);
        if (field == 12) majflt = std::stoull(tok);
    }
    total_faults = minflt + majflt;
    return true;
}
#endif

struct FrameQueue {
    std::mutex mtx;
    std::condition_variable cv;
    std::deque<ControlFrame> frames;
    bool eof = false;
    bool proto_err = false;

    void push(const ControlFrame& f) {
        {
            std::lock_guard<std::mutex> lk(mtx);
            frames.push_back(f);
        }
        cv.notify_one();
    }

    void mark_eof(bool err) {
        {
            std::lock_guard<std::mutex> lk(mtx);
            eof = true;
            if (err) proto_err = true;
        }
        cv.notify_all();
    }

    bool has_proto_err() {
        std::lock_guard<std::mutex> lk(mtx);
        return proto_err;
    }

    bool has_pending() {
        std::lock_guard<std::mutex> lk(mtx);
        return !frames.empty();
    }

    // returns: 1 = got frame, 0 = timeout, -1 = eof/proto_err
    int pop_until(ControlFrame& out, Clock::time_point deadline) {
        out = ControlFrame{};
        std::unique_lock<std::mutex> lk(mtx);
        bool ready = cv.wait_until(lk, deadline, [&]() { return !frames.empty() || eof; });
        if (!frames.empty()) {
            out = frames.front();
            frames.pop_front();
            return 1;
        }
        if (eof) return -1;
        return ready ? -1 : 0;
    }
};

struct HostMappedShm {
    uint8_t* base = nullptr;
    size_t size = 0;
    std::string path;
#ifdef _WIN32
    HANDLE h_file = INVALID_HANDLE_VALUE;
    HANDLE h_map = nullptr;
#else
    int fd = -1;
#endif

    bool create_and_touch(const std::string& file_path, size_t total_bytes) {
        path = file_path;
        size = total_bytes;
#ifdef _WIN32
        h_file = CreateFileA(
            path.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        if (h_file == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER li{};
        li.QuadPart = static_cast<LONGLONG>(total_bytes);
        if (!SetFilePointerEx(h_file, li, nullptr, FILE_BEGIN) || !SetEndOfFile(h_file)) {
            return false;
        }
        h_map = CreateFileMappingA(h_file, nullptr, PAGE_READWRITE, 0, 0, nullptr);
        if (!h_map) return false;
        void* p = MapViewOfFile(h_map, FILE_MAP_ALL_ACCESS, 0, 0, total_bytes);
        if (!p) return false;
        base = static_cast<uint8_t*>(p);
#else
        fd = ::open(path.c_str(), O_CREAT | O_RDWR | O_TRUNC, 0600);
        if (fd < 0) return false;
        if (::ftruncate(fd, static_cast<off_t>(total_bytes)) != 0) return false;
        void* p = ::mmap(nullptr, total_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (p == MAP_FAILED) return false;
        base = static_cast<uint8_t*>(p);
#endif
        if ((reinterpret_cast<uintptr_t>(base) % kAlign) != 0) return false;
        pretouch_pages(base, total_bytes);
        return true;
    }

    void close_and_remove() {
#ifdef _WIN32
        if (base) { UnmapViewOfFile(base); base = nullptr; }
        if (h_map) { CloseHandle(h_map); h_map = nullptr; }
        if (h_file != INVALID_HANDLE_VALUE) { CloseHandle(h_file); h_file = INVALID_HANDLE_VALUE; }
        if (!path.empty()) { DeleteFileA(path.c_str()); path.clear(); }
#else
        if (base) { ::munmap(base, size); base = nullptr; }
        if (fd >= 0) { ::close(fd); fd = -1; }
        if (!path.empty()) { ::unlink(path.c_str()); path.clear(); }
#endif
    }

    ~HostMappedShm() { close_and_remove(); }
};

} // namespace

int main(int argc, char** argv) {
    std::string driver_exe;
    std::string scenario_path;
    std::string ref_path;
    std::string shm_dir;
    std::string dump_out_path;
    int32_t num_threads = 8;
    double time_limit_s = 90.0;
    double hello_timeout_ms = 500.0;
    int32_t mem_limit_mb = 1024;
    bool pin_cores = true;
    uint64_t min_shm_bytes = 0;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--driver" && i + 1 < argc) driver_exe = argv[++i];
        else if (a == "--scenario" && i + 1 < argc) scenario_path = argv[++i];
        else if (a == "--ref" && i + 1 < argc) ref_path = argv[++i];
        else if (a == "--shm-dir" && i + 1 < argc) shm_dir = argv[++i];
        else if (a == "--dump-out" && i + 1 < argc) dump_out_path = argv[++i];
        else if (a == "--threads" && i + 1 < argc) num_threads = std::stoi(argv[++i]);
        else if (a == "--time-limit" && i + 1 < argc) time_limit_s = std::stod(argv[++i]);
        else if (a == "--hello-ms" && i + 1 < argc) hello_timeout_ms = std::stod(argv[++i]);
        else if (a == "--mem-mb" && i + 1 < argc) mem_limit_mb = std::stoi(argv[++i]);
        else if (a == "--min-shm-bytes" && i + 1 < argc) min_shm_bytes = std::stoull(argv[++i]);
        else if (a == "--no-pin") pin_cores = false;
    }

    if (driver_exe.empty() || scenario_path.empty()) {
        std::cerr << "Usage: host_runner --driver <exe> --scenario <bin> [--ref <ref.bin>] "
                     "[--threads 8] [--time-limit 90] [--hello-ms 500] [--mem-mb 1024]\n";
        return 2;
    }

    ScenarioData scen;
    try {
        scen = load_scenario(scenario_path);
    } catch (const std::exception& ex) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"" << json_escape(ex.what()) << "\"}\n";
        return 1;
    }

    ReferenceData ref;
    bool has_ref = false;
    if (!ref_path.empty()) {
        try {
            ref = load_reference(ref_path);
            if (ref.N != scen.N || ref.C != scen.C || ref.Q != scen.Q) {
                throw std::runtime_error("Reference dimensions do not match scenario");
            }
            has_ref = true;
        } catch (const std::exception& ex) {
            std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"" << json_escape(ex.what()) << "\"}\n";
            return 1;
        }
    }

    ShmLayout layout{};
    if (!compute_shm_layout(scen.N, scen.Dp, scen.C, scen.max_patch_count, layout)) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"ShmLayout overflow\"}\n";
        return 1;
    }
    uint64_t alloc_shm_bytes = std::max(layout.total_bytes, min_shm_bytes);
    alloc_shm_bytes = (alloc_shm_bytes + 4095u) & ~uint64_t(4095u);

    if (shm_dir.empty()) {
#ifdef _WIN32
        char tmpbuf[MAX_PATH];
        DWORD n = GetTempPathA(MAX_PATH, tmpbuf);
        shm_dir = (n > 0) ? std::string(tmpbuf, n) : ".";
#else
        shm_dir = "/tmp";
#endif
    }
    std::string shm_file = shm_dir;
    if (!shm_file.empty() && shm_file.back() != '/' && shm_file.back() != '\\') {
        shm_file.push_back('/');
    }
    auto now_ns = std::chrono::steady_clock::now().time_since_epoch().count();
#ifdef _WIN32
    shm_file += "fmmq_shm_" + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(now_ns) + ".bin";
#else
    shm_file += "fmmq_shm_" + std::to_string(getpid()) + "_" + std::to_string(now_ns) + ".bin";
#endif

    HostMappedShm shm;
    if (!shm.create_and_touch(shm_file, static_cast<size_t>(alloc_shm_bytes))) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"Failed to allocate shared memory\"}\n";
        return 1;
    }

    // Pre-allocate and pre-touch all Q private host snapshots before timing starts
    const size_t nc = static_cast<size_t>(scen.N) * static_cast<size_t>(scen.C);
    std::vector<float> host_snapshots(static_cast<size_t>(scen.Q) * nc, 0.0f);
    pretouch_pages(host_snapshots.data(), host_snapshots.size() * sizeof(float));

    std::string verdict = "SYSERR";
    std::string msg;
    std::string topo_note;
    std::string diag_log;
    double hello_ms = 0.0;
    double prepare_ms = 0.0;
    double t_sub_s = 0.0;
    double peak_commit_mb = 0.0;
    double peak_rss_mb = 0.0;
    uint64_t page_faults_in_window = 0;
    int exit_code = -1;
    std::vector<QueryEval> q_evals(static_cast<size_t>(scen.Q));
    int32_t queries_completed = 0;

    FrameQueue rx_queue;
    std::mutex diag_mtx;
    static constexpr size_t kMaxDiagBytes = 65536;

#ifdef _WIN32
    SECURITY_ATTRIBUTES sa_inh{};
    sa_inh.nLength = sizeof(sa_inh);
    sa_inh.bInheritHandle = TRUE;

    HANDLE c2s_r = INVALID_HANDLE_VALUE, c2s_w = INVALID_HANDLE_VALUE;
    HANDLE s2c_r = INVALID_HANDLE_VALUE, s2c_w = INVALID_HANDLE_VALUE;
    HANDLE diag_r = INVALID_HANDLE_VALUE, diag_w = INVALID_HANDLE_VALUE;
    HANDLE nul_in = INVALID_HANDLE_VALUE;

    bool pipes_ok = CreatePipe(&c2s_r, &c2s_w, &sa_inh, 0) &&
                    CreatePipe(&s2c_r, &s2c_w, &sa_inh, 0) &&
                    CreatePipe(&diag_r, &diag_w, &sa_inh, 0);
    if (!pipes_ok) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"CreatePipe failed\"}\n";
        return 1;
    }
    SetHandleInformation(c2s_w, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(s2c_r, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(diag_r, HANDLE_FLAG_INHERIT, 0);

    nul_in = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                         &sa_inh, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    // Create Windows Job Object
    HANDLE h_job = CreateJobObjectA(nullptr, nullptr);
    if (h_job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
        DWORD flags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE |
                      JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
        jeli.BasicLimitInformation.ActiveProcessLimit = 1;
        if (mem_limit_mb > 0) {
            // Add +64 MiB headroom so (mem_limit, mem_limit+64] triggers clean MLE detection via PeakJobMemoryUsed
            SIZE_T hard_cap = static_cast<SIZE_T>(mem_limit_mb + 64) * 1024ull * 1024ull;
            flags |= JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_JOB_MEMORY;
            jeli.ProcessMemoryLimit = hard_cap;
            jeli.JobMemoryLimit = hard_cap;
        }
        if (pin_cores) {
            DWORD_PTR mask = compute_physical_core_mask(num_threads, topo_note);
            if (mask != 0) {
                flags |= JOB_OBJECT_LIMIT_AFFINITY;
                jeli.BasicLimitInformation.Affinity = mask;
            }
        }
        jeli.BasicLimitInformation.LimitFlags = flags;
        if (!SetInformationJobObject(h_job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli))) {
            // Retry without affinity if restricted by parent job
            jeli.BasicLimitInformation.LimitFlags &= ~JOB_OBJECT_LIMIT_AFFINITY;
            SetInformationJobObject(h_job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
            topo_note += ";affinity_fallback";
        }
    }

    // Build validated runtime environment block (case-insensitive dedup + sorted per Win32 spec)
    std::vector<std::pair<std::string, std::string>> env_kv;
    auto set_env = [&](const std::string& key, const std::string& val) {
        std::string key_u = key;
        for (char& ch : key_u) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        for (auto& kv : env_kv) {
            std::string ku = kv.first;
            for (char& ch : ku) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (ku == key_u) { kv.second = val; return; }
        }
        env_kv.emplace_back(key, val);
    };
    auto push_env_if_set = [&](const char* name) {
        const char* v = std::getenv(name);
        if (v && *v) set_env(name, v);
    };
    push_env_if_set("PATH");
    push_env_if_set("SystemRoot");
    push_env_if_set("WINDIR");
    push_env_if_set("TEMP");
    push_env_if_set("TMP");
    set_env("OMP_NUM_THREADS", std::to_string(num_threads));
    set_env("OMP_DYNAMIC", "FALSE");
    set_env("OMP_MAX_ACTIVE_LEVELS", "1");
    set_env("OMP_WAIT_POLICY", "PASSIVE");
    set_env("OMP_STACKSIZE", "8M");
    // Windows Job Object enforces physical-core affinity via JOB_OBJECT_LIMIT_AFFINITY;
    // disable libgomp self-binding to avoid unsupported-affinity warnings/overhead (§4.2).
    set_env("OMP_PROC_BIND", "FALSE");

    std::sort(env_kv.begin(), env_kv.end(), [](const auto& a, const auto& b) {
        std::string au = a.first, bu = b.first;
        for (char& ch : au) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        for (char& ch : bu) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        return au < bu;
    });
    std::string env_block;
    for (const auto& kv : env_kv) {
        env_block.append(kv.first).append("=").append(kv.second);
        env_block.push_back('\0');
    }
    env_block.push_back('\0');

    std::ostringstream cmd_oss;
    cmd_oss << "\"" << driver_exe << "\""
            << " --shm \"" << shm.path << "\""
            << " --shm-bytes " << alloc_shm_bytes
            << " --ctrl-in " << reinterpret_cast<uintptr_t>(c2s_r)
            << " --ctrl-out " << reinterpret_cast<uintptr_t>(s2c_w);
    std::string cmd_str = cmd_oss.str();
    std::vector<char> cmd_mut(cmd_str.begin(), cmd_str.end());
    cmd_mut.push_back('\0');

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = (nul_in != INVALID_HANDLE_VALUE) ? nul_in : GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = diag_w;
    si.hStdError = diag_w;

    PROCESS_INFORMATION pi{};
    BOOL ok_proc = CreateProcessA(
        nullptr,
        cmd_mut.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_SUSPENDED | CREATE_NO_WINDOW,
        env_block.data(),
        nullptr,
        &si,
        &pi
    );

    // Close child-side pipe ends in host
    CloseHandle(c2s_r);
    CloseHandle(s2c_w);
    CloseHandle(diag_w);
    if (nul_in != INVALID_HANDLE_VALUE) CloseHandle(nul_in);

    if (!ok_proc) {
        CloseHandle(c2s_w);
        CloseHandle(s2c_r);
        CloseHandle(diag_r);
        if (h_job) CloseHandle(h_job);
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"CreateProcessA failed\"}\n";
        return 1;
    }

    if (h_job) {
        AssignProcessToJobObject(h_job, pi.hProcess);
    }

    // Start reader and diagnostic drainer threads before resuming child
    std::thread rx_thread([&]() {
        while (true) {
            ControlFrame cf{};
            uint8_t* p = reinterpret_cast<uint8_t*>(&cf);
            size_t got = 0;
            bool ok = true;
            while (got < sizeof(cf)) {
                DWORD chunk = 0;
                if (!ReadFile(s2c_r, p + got, static_cast<DWORD>(sizeof(cf) - got), &chunk, nullptr) || chunk == 0) {
                    ok = false;
                    break;
                }
                got += chunk;
            }
            if (!ok) {
                rx_queue.mark_eof(got != 0);
                break;
            }
            if (cf.magic != kFrameMagic) {
                rx_queue.mark_eof(true);
                break;
            }
            rx_queue.push(cf);
        }
    });

    std::thread diag_thread([&]() {
        char buf[4096];
        DWORD chunk = 0;
        while (ReadFile(diag_r, buf, sizeof(buf), &chunk, nullptr) && chunk > 0) {
            std::lock_guard<std::mutex> lk(diag_mtx);
            if (diag_log.size() < kMaxDiagBytes) {
                size_t take = std::min<size_t>(chunk, kMaxDiagBytes - diag_log.size());
                diag_log.append(buf, take);
            }
        }
    });

    auto send_ctrl = [&](Cmd cmd, uint32_t seq, uint32_t aux_u32 = 0, float fa = 0.0f, float fb = 0.0f) -> bool {
        ControlFrame cf{};
        cf.magic = kFrameMagic;
        cf.cmd = static_cast<uint32_t>(cmd);
        cf.seq = seq;
        cf.aux_u32 = aux_u32;
        cf.aux_f32_a = fa;
        cf.aux_f32_b = fb;
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&cf);
        size_t sent = 0;
        while (sent < sizeof(cf)) {
            DWORD chunk = 0;
            if (!WriteFile(c2s_w, p + sent, static_cast<DWORD>(sizeof(cf) - sent), &chunk, nullptr) || chunk == 0) {
                return false;
            }
            sent += chunk;
        }
        return true;
    };

    auto query_mem_and_faults = [&](uint64_t& faults_out, double& commit_mb_out, double& ws_mb_out) {
        PROCESS_MEMORY_COUNTERS_EX pmc{};
        pmc.cb = sizeof(pmc);
        if (GetProcessMemoryInfo(pi.hProcess, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
            faults_out = pmc.PageFaultCount;
            ws_mb_out = static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
            commit_mb_out = static_cast<double>(pmc.PeakPagefileUsage) / (1024.0 * 1024.0);
        }
        if (h_job) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
            DWORD ret = 0;
            if (QueryInformationJobObject(h_job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli), &ret)) {
                double jpeak = static_cast<double>(std::max(jeli.PeakProcessMemoryUsed, jeli.PeakJobMemoryUsed)) / (1024.0 * 1024.0);
                if (jpeak > commit_mb_out) commit_mb_out = jpeak;
            }
        }
    };

    auto kill_child = [&]() {
        if (h_job) {
            TerminateJobObject(h_job, 137);
        } else {
            TerminateProcess(pi.hProcess, 137);
        }
    };

    auto t_launch = Clock::now();
    ResumeThread(pi.hThread);

    // 1. Wait for HELLO (500ms budget, shared memory currently empty/zeros)
    ControlFrame cf{};
    auto hello_deadline = t_launch + std::chrono::microseconds(static_cast<int64_t>(hello_timeout_ms * 1000.0));
    int r_hello = rx_queue.pop_until(cf, hello_deadline);
    hello_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_launch).count();

    bool run_ok = true;
    auto classify_bad_reply = [&](int r_code, const ControlFrame& f_got, const std::string& phase) {
        if (r_code < 0) {
            if (rx_queue.has_proto_err()) {
                verdict = "PROTO";
                msg = "Corrupt or truncated control frame during " + phase;
            } else {
                verdict = "RE";
                msg = "Child process terminated unexpectedly during " + phase;
            }
        } else if (f_got.cmd == static_cast<uint32_t>(Cmd::ERR)) {
            verdict = (f_got.status == 99) ? "MLE" : "RE";
            msg = "Driver reported error during " + phase + " (status=" + std::to_string(f_got.status) + ")";
        } else {
            verdict = "PROTO";
            msg = "Unexpected control frame during " + phase +
                  " (cmd=" + std::to_string(f_got.cmd) + ", seq=" + std::to_string(f_got.seq) + ")";
        }
        run_ok = false;
        kill_child();
    };

    if (r_hello == 0) {
        verdict = "HELLO_TLE";
        msg = "Startup HELLO handshake timed out";
        run_ok = false;
        kill_child();
    } else if (r_hello < 0) {
        classify_bad_reply(r_hello, cf, "HELLO");
    } else if (cf.cmd != static_cast<uint32_t>(Cmd::HELLO) || cf.seq != 0 || cf.aux_u32 != kProtoVersion) {
        verdict = "PROTO";
        msg = "Invalid HELLO frame (cmd=" + std::to_string(cf.cmd) + ", seq=" + std::to_string(cf.seq) + ")";
        run_ok = false;
        kill_child();
    } else if (rx_queue.has_pending()) {
        verdict = "PROTO";
        msg = "Unsolicited extra control frame queued after HELLO";
        run_ok = false;
        kill_child();
    }

    uint64_t faults_start = 0, faults_end = 0;
    double tmp_c = 0.0, tmp_ws = 0.0;

    if (run_ok) {
        query_mem_and_faults(faults_start, tmp_c, tmp_ws);

        // 2. Start monotonic scene clock BEFORE writing initial medium into shared memory (§4.3)
        auto t_scene_start = Clock::now();
        auto scene_deadline = t_scene_start + std::chrono::microseconds(static_cast<int64_t>(time_limit_s * 1e6));

        // Write header + initial medium
        ShmHeader hdr{};
        hdr.magic = kShmMagic;
        hdr.version = kProtoVersion;
        hdr.N = scen.N;
        hdr.Dp = scen.Dp;
        hdr.C = scen.C;
        hdr.Q = scen.Q;
        hdr.max_patch_count = scen.max_patch_count;
        hdr.num_threads = num_threads;
        hdr.beta = scen.beta;
        hdr.sigma = scen.sigma;
        hdr.tau = scen.tau;
        hdr.gamma_max = scen.gamma_max;
        hdr.tol = scen.tol;
        hdr.flags = scen.flags;
        hdr.total_bytes = layout.total_bytes;
        hdr.off_P = layout.off_P;
        hdr.off_Omega = layout.off_Omega;
        hdr.off_Phi = layout.off_Phi;
        hdr.off_Length = layout.off_Length;
        hdr.off_Gamma = layout.off_Gamma;
        hdr.off_Ks = layout.off_Ks;
        hdr.off_W = layout.off_W;
        hdr.off_B = layout.off_B;
        hdr.off_EnvelopeAxis = layout.off_EnvelopeAxis;
        hdr.off_patch_node = layout.off_patch_node;
        hdr.off_patch_P = layout.off_patch_P;
        hdr.off_patch_Omega = layout.off_patch_Omega;
        hdr.off_patch_Phi = layout.off_patch_Phi;
        hdr.off_patch_Length = layout.off_patch_Length;
        hdr.off_X = layout.off_X;
        hdr.off_Z_out = layout.off_Z_out;

        std::memcpy(shm.base, &hdr, sizeof(hdr));
        std::memcpy(shm.base + layout.off_P, scen.P.data(), scen.P.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Omega, scen.Omega.data(), scen.Omega.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Phi, scen.Phi.data(), scen.Phi.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Length, scen.Length.data(), scen.Length.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Gamma, scen.Gamma.data(), scen.Gamma.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Ks, scen.Ks.data(), scen.Ks.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_W, scen.W.data(), scen.W.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_B, scen.B.data(), scen.B.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_EnvelopeAxis, scen.EnvelopeAxis.data(), scen.EnvelopeAxis.size() * sizeof(float));
        std::atomic_thread_fence(std::memory_order_release);

        if (!send_ctrl(Cmd::PREPARE, 0)) {
            verdict = "RE";
            msg = "Failed to send PREPARE";
            run_ok = false;
            kill_child();
        } else {
            int r_prep = rx_queue.pop_until(cf, scene_deadline);
            auto t_prep_done = Clock::now();
            prepare_ms = std::chrono::duration<double, std::milli>(t_prep_done - t_scene_start).count();
            if (r_prep == 0) {
                verdict = "TLE";
                msg = "Timed out during create_solver";
                run_ok = false;
                kill_child();
            } else if (r_prep < 0 || cf.cmd != static_cast<uint32_t>(Cmd::PREPARED) || cf.seq != 0) {
                classify_bad_reply(r_prep, cf, "PREPARE");
            } else if (rx_queue.has_pending()) {
                verdict = "PROTO";
                msg = "Unsolicited extra control frame queued after PREPARED";
                run_ok = false;
                kill_child();
            }
        }

        // 3. Query loop
        for (int32_t q = 0; run_ok && q < scen.Q; ++q) {
            auto t_q_start = Clock::now();
            const QueryData& qd = scen.queries[static_cast<size_t>(q)];
            if (qd.patch_count > 0) {
                std::memcpy(shm.base + layout.off_patch_node, qd.node.data(), qd.node.size() * sizeof(int32_t));
                std::memcpy(shm.base + layout.off_patch_P, qd.P.data(), qd.P.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Omega, qd.Omega.data(), qd.Omega.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Phi, qd.Phi.data(), qd.Phi.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Length, qd.Length.data(), qd.Length.size() * sizeof(float));
            }
            std::memcpy(shm.base + layout.off_X, qd.X.data(), qd.X.size() * sizeof(float));
            // Poison Z_out with NaN to ensure contestant actually writes every element
            float nan_val = std::numeric_limits<float>::quiet_NaN();
            float* z_slot = reinterpret_cast<float*>(shm.base + layout.off_Z_out);
            std::fill(z_slot, z_slot + nc, nan_val);
            std::atomic_thread_fence(std::memory_order_release);

            if (!send_ctrl(Cmd::SOLVE, static_cast<uint32_t>(q),
                           static_cast<uint32_t>(qd.patch_count), qd.stretch_base, qd.feedback_gain)) {
                verdict = "RE";
                msg = "Failed to send SOLVE for query " + std::to_string(q);
                run_ok = false;
                kill_child();
                break;
            }

            int r_sol = rx_queue.pop_until(cf, scene_deadline);
            if (r_sol == 0) {
                verdict = "TLE";
                msg = "Timed out on query " + std::to_string(q);
                run_ok = false;
                kill_child();
                break;
            } else if (r_sol < 0 || cf.cmd != static_cast<uint32_t>(Cmd::SOLVED) || cf.seq != static_cast<uint32_t>(q)) {
                classify_bad_reply(r_sol, cf, "query " + std::to_string(q));
                break;
            } else if (rx_queue.has_pending()) {
                verdict = "PROTO";
                msg = "Unsolicited extra control frame queued after query " + std::to_string(q);
                run_ok = false;
                kill_child();
                break;
            }

            std::atomic_thread_fence(std::memory_order_acquire);
            std::memcpy(host_snapshots.data() + static_cast<size_t>(q) * nc,
                        shm.base + layout.off_Z_out, nc * sizeof(float));
            q_evals[static_cast<size_t>(q)].solve_ms =
                std::chrono::duration<double, std::milli>(Clock::now() - t_q_start).count();
            queries_completed = q + 1;
        }

        auto t_scene_end = Clock::now();
        t_sub_s = std::chrono::duration<double>(t_scene_end - t_scene_start).count();
        query_mem_and_faults(faults_end, peak_commit_mb, peak_rss_mb);
        page_faults_in_window = (faults_end >= faults_start) ? (faults_end - faults_start) : 0;

        if (run_ok) {
            if (t_sub_s > time_limit_s) {
                verdict = "TLE";
                msg = "Exceeded scene wall time limit";
                run_ok = false;
                kill_child();
            } else {
                send_ctrl(Cmd::SHUTDOWN, static_cast<uint32_t>(scen.Q));
            }
        }
    }

    CloseHandle(c2s_w);
    if (WaitForSingleObject(pi.hProcess, 1500) == WAIT_TIMEOUT) {
        kill_child();
        WaitForSingleObject(pi.hProcess, 1000);
    }
    DWORD wexit = 0;
    if (GetExitCodeProcess(pi.hProcess, &wexit)) {
        exit_code = static_cast<int>(wexit);
    }
    double final_commit_mb = 0.0, final_ws_mb = 0.0;
    query_mem_and_faults(faults_end, final_commit_mb, final_ws_mb);
    peak_commit_mb = std::max(peak_commit_mb, final_commit_mb);
    peak_rss_mb = std::max(peak_rss_mb, final_ws_mb);
    const bool win_oom_exit = (wexit == 0xC0000017u || wexit == 0xC000012Du);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (h_job) CloseHandle(h_job);

    rx_thread.join();
    diag_thread.join();
    CloseHandle(s2c_r);
    CloseHandle(diag_r);

#else
    // POSIX / Linux implementation
    int c2s[2], s2c[2], diag_p[2];
    if (::pipe(c2s) != 0 || ::pipe(s2c) != 0 || ::pipe(diag_p) != 0) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"pipe() failed\"}\n";
        return 1;
    }

    std::vector<int> linux_cpus;
    if (pin_cores) {
        linux_cpus = compute_linux_physical_cpus(num_threads, topo_note);
    }

    // Build minimal validated runtime environment (§4.2) before fork()
    std::vector<std::string> linux_env_store;
    const char* host_path = std::getenv("PATH");
    linux_env_store.push_back(std::string("PATH=") + (host_path && *host_path ? host_path : "/usr/bin:/bin"));
    linux_env_store.push_back("OMP_NUM_THREADS=" + std::to_string(num_threads));
    linux_env_store.push_back("OMP_DYNAMIC=FALSE");
    linux_env_store.push_back("OMP_MAX_ACTIVE_LEVELS=1");
    linux_env_store.push_back("OMP_WAIT_POLICY=PASSIVE");
    linux_env_store.push_back("OMP_STACKSIZE=8M");
    linux_env_store.push_back("MALLOC_ARENA_MAX=2");
    const char* no_omp_bind = std::getenv("AVL_NO_OMP_BIND");
    if (no_omp_bind && *no_omp_bind == '1') {
        linux_env_store.push_back("OMP_PROC_BIND=FALSE");
    } else {
        linux_env_store.push_back("OMP_PROC_BIND=close");
        linux_env_store.push_back("OMP_PLACES=cores");
    }

    pid_t pid = ::fork();
    if (pid < 0) {
        std::cout << "{\"verdict\":\"SYSERR\",\"msg\":\"fork() failed\"}\n";
        return 1;
    }
    if (pid == 0) {
        ::close(c2s[1]);
        ::close(s2c[0]);
        ::close(diag_p[0]);

        int nul_fd = ::open("/dev/null", O_RDONLY);
        if (nul_fd >= 0) {
            ::dup2(nul_fd, STDIN_FILENO);
            if (nul_fd > 2) ::close(nul_fd);
        }
        ::dup2(diag_p[1], STDOUT_FILENO);
        ::dup2(diag_p[1], STDERR_FILENO);
        if (diag_p[1] > 2) ::close(diag_p[1]);

        if (pin_cores && !linux_cpus.empty()) {
            cpu_set_t set;
            CPU_ZERO(&set);
            for (int c : linux_cpus) CPU_SET(c, &set);
            ::sched_setaffinity(0, sizeof(set), &set);
        }
        {
            struct rlimit rl_core {0, 0};
            ::setrlimit(RLIMIT_CORE, &rl_core);
        }
        if (mem_limit_mb > 0) {
            // RLIMIT_AS initial headroom (+320 MiB over 1024 MiB = 1344 MiB per §5.1)
            struct rlimit rl {};
            rlim_t lim = static_cast<rlim_t>(mem_limit_mb + 320) * 1024ull * 1024ull;
            rl.rlim_cur = lim;
            rl.rlim_max = lim;
            ::setrlimit(RLIMIT_AS, &rl);
        }
        ::prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);

        std::string s_bytes = std::to_string(alloc_shm_bytes);
        std::string s_in = std::to_string(c2s[0]);
        std::string s_out = std::to_string(s2c[1]);
        std::vector<char*> cargv = {
            const_cast<char*>(driver_exe.c_str()),
            const_cast<char*>("--shm"), const_cast<char*>(shm.path.c_str()),
            const_cast<char*>("--shm-bytes"), const_cast<char*>(s_bytes.c_str()),
            const_cast<char*>("--ctrl-in"), const_cast<char*>(s_in.c_str()),
            const_cast<char*>("--ctrl-out"), const_cast<char*>(s_out.c_str()),
            nullptr
        };
        std::vector<char*> cenvp;
        cenvp.reserve(linux_env_store.size() + 1);
        for (auto& s : linux_env_store) cenvp.push_back(const_cast<char*>(s.c_str()));
        cenvp.push_back(nullptr);
        ::execve(driver_exe.c_str(), cargv.data(), cenvp.data());
        ::_exit(127);
    }

    ::close(c2s[0]);
    ::close(s2c[1]);
    ::close(diag_p[1]);

    std::thread rx_thread([&]() {
        while (true) {
            ControlFrame cf{};
            uint8_t* p = reinterpret_cast<uint8_t*>(&cf);
            size_t got = 0;
            bool ok = true;
            while (got < sizeof(cf)) {
                ssize_t r = ::read(s2c[0], p + got, sizeof(cf) - got);
                if (r < 0 && errno == EINTR) continue;
                if (r <= 0) { ok = false; break; }
                got += static_cast<size_t>(r);
            }
            if (!ok) {
                rx_queue.mark_eof(got != 0);
                break;
            }
            if (cf.magic != kFrameMagic) {
                rx_queue.mark_eof(true);
                break;
            }
            rx_queue.push(cf);
        }
    });

    std::thread diag_thread([&]() {
        char buf[4096];
        while (true) {
            ssize_t r = ::read(diag_p[0], buf, sizeof(buf));
            if (r < 0 && errno == EINTR) continue;
            if (r <= 0) break;
            std::lock_guard<std::mutex> lk(diag_mtx);
            if (diag_log.size() < kMaxDiagBytes) {
                size_t take = std::min<size_t>(static_cast<size_t>(r), kMaxDiagBytes - diag_log.size());
                diag_log.append(buf, take);
            }
        }
    });

    auto send_ctrl = [&](Cmd cmd, uint32_t seq, uint32_t aux_u32 = 0, float fa = 0.0f, float fb = 0.0f) -> bool {
        ControlFrame cf{};
        cf.magic = kFrameMagic;
        cf.cmd = static_cast<uint32_t>(cmd);
        cf.seq = seq;
        cf.aux_u32 = aux_u32;
        cf.aux_f32_a = fa;
        cf.aux_f32_b = fb;
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&cf);
        size_t sent = 0;
        while (sent < sizeof(cf)) {
            ssize_t w = ::write(c2s[1], p + sent, sizeof(cf) - sent);
            if (w < 0 && errno == EINTR) continue;
            if (w <= 0) return false;
            sent += static_cast<size_t>(w);
        }
        return true;
    };

    auto kill_child = [&]() { ::kill(pid, SIGKILL); };

    auto t_launch = Clock::now();
    ControlFrame cf{};
    auto hello_deadline = t_launch + std::chrono::microseconds(static_cast<int64_t>(hello_timeout_ms * 1000.0));
    int r_hello = rx_queue.pop_until(cf, hello_deadline);
    hello_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_launch).count();

    bool run_ok = true;
    auto classify_bad_reply = [&](int r_code, const ControlFrame& f_got, const std::string& phase) {
        if (r_code < 0) {
            if (rx_queue.has_proto_err()) {
                verdict = "PROTO";
                msg = "Corrupt or truncated control frame during " + phase;
            } else {
                verdict = "RE";
                msg = "Child process terminated unexpectedly during " + phase;
            }
        } else if (f_got.cmd == static_cast<uint32_t>(Cmd::ERR)) {
            verdict = (f_got.status == 99) ? "MLE" : "RE";
            msg = "Driver reported error during " + phase + " (status=" + std::to_string(f_got.status) + ")";
        } else {
            verdict = "PROTO";
            msg = "Unexpected control frame during " + phase +
                  " (cmd=" + std::to_string(f_got.cmd) + ", seq=" + std::to_string(f_got.seq) + ")";
        }
        run_ok = false;
        kill_child();
    };

    if (r_hello == 0) {
        verdict = "HELLO_TLE";
        msg = "Startup HELLO handshake timed out";
        run_ok = false;
        kill_child();
    } else if (r_hello < 0) {
        classify_bad_reply(r_hello, cf, "HELLO");
    } else if (cf.cmd != static_cast<uint32_t>(Cmd::HELLO) || cf.seq != 0 || cf.aux_u32 != kProtoVersion) {
        verdict = "PROTO";
        msg = "Invalid HELLO frame";
        run_ok = false;
        kill_child();
    } else if (rx_queue.has_pending()) {
        verdict = "PROTO";
        msg = "Unsolicited extra control frame queued after HELLO";
        run_ok = false;
        kill_child();
    }

    uint64_t faults_start = 0, faults_end = 0;
    bool got_proc_faults = false;
    if (run_ok) {
        got_proc_faults = read_linux_proc_faults(pid, faults_start);
        auto t_scene_start = Clock::now();
        auto scene_deadline = t_scene_start + std::chrono::microseconds(static_cast<int64_t>(time_limit_s * 1e6));

        ShmHeader hdr{};
        hdr.magic = kShmMagic;
        hdr.version = kProtoVersion;
        hdr.N = scen.N;
        hdr.Dp = scen.Dp;
        hdr.C = scen.C;
        hdr.Q = scen.Q;
        hdr.max_patch_count = scen.max_patch_count;
        hdr.num_threads = num_threads;
        hdr.beta = scen.beta;
        hdr.sigma = scen.sigma;
        hdr.tau = scen.tau;
        hdr.gamma_max = scen.gamma_max;
        hdr.tol = scen.tol;
        hdr.flags = scen.flags;
        hdr.total_bytes = layout.total_bytes;
        hdr.off_P = layout.off_P;
        hdr.off_Omega = layout.off_Omega;
        hdr.off_Phi = layout.off_Phi;
        hdr.off_Length = layout.off_Length;
        hdr.off_Gamma = layout.off_Gamma;
        hdr.off_Ks = layout.off_Ks;
        hdr.off_W = layout.off_W;
        hdr.off_B = layout.off_B;
        hdr.off_EnvelopeAxis = layout.off_EnvelopeAxis;
        hdr.off_patch_node = layout.off_patch_node;
        hdr.off_patch_P = layout.off_patch_P;
        hdr.off_patch_Omega = layout.off_patch_Omega;
        hdr.off_patch_Phi = layout.off_patch_Phi;
        hdr.off_patch_Length = layout.off_patch_Length;
        hdr.off_X = layout.off_X;
        hdr.off_Z_out = layout.off_Z_out;

        std::memcpy(shm.base, &hdr, sizeof(hdr));
        std::memcpy(shm.base + layout.off_P, scen.P.data(), scen.P.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Omega, scen.Omega.data(), scen.Omega.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Phi, scen.Phi.data(), scen.Phi.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Length, scen.Length.data(), scen.Length.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Gamma, scen.Gamma.data(), scen.Gamma.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_Ks, scen.Ks.data(), scen.Ks.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_W, scen.W.data(), scen.W.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_B, scen.B.data(), scen.B.size() * sizeof(float));
        std::memcpy(shm.base + layout.off_EnvelopeAxis, scen.EnvelopeAxis.data(), scen.EnvelopeAxis.size() * sizeof(float));
        std::atomic_thread_fence(std::memory_order_release);

        if (!send_ctrl(Cmd::PREPARE, 0)) {
            verdict = "RE";
            msg = "Failed to send PREPARE";
            run_ok = false;
            kill_child();
        } else {
            int r_prep = rx_queue.pop_until(cf, scene_deadline);
            prepare_ms = std::chrono::duration<double, std::milli>(Clock::now() - t_scene_start).count();
            if (r_prep == 0) {
                verdict = "TLE";
                msg = "Timed out during create_solver";
                run_ok = false;
                kill_child();
            } else if (r_prep < 0 || cf.cmd != static_cast<uint32_t>(Cmd::PREPARED) || cf.seq != 0) {
                classify_bad_reply(r_prep, cf, "PREPARE");
            } else if (rx_queue.has_pending()) {
                verdict = "PROTO";
                msg = "Unsolicited extra control frame queued after PREPARED";
                run_ok = false;
                kill_child();
            }
        }

        for (int32_t q = 0; run_ok && q < scen.Q; ++q) {
            auto t_q_start = Clock::now();
            const QueryData& qd = scen.queries[static_cast<size_t>(q)];
            if (qd.patch_count > 0) {
                std::memcpy(shm.base + layout.off_patch_node, qd.node.data(), qd.node.size() * sizeof(int32_t));
                std::memcpy(shm.base + layout.off_patch_P, qd.P.data(), qd.P.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Omega, qd.Omega.data(), qd.Omega.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Phi, qd.Phi.data(), qd.Phi.size() * sizeof(float));
                std::memcpy(shm.base + layout.off_patch_Length, qd.Length.data(), qd.Length.size() * sizeof(float));
            }
            std::memcpy(shm.base + layout.off_X, qd.X.data(), qd.X.size() * sizeof(float));
            float nan_val = std::numeric_limits<float>::quiet_NaN();
            float* z_slot = reinterpret_cast<float*>(shm.base + layout.off_Z_out);
            std::fill(z_slot, z_slot + nc, nan_val);
            std::atomic_thread_fence(std::memory_order_release);

            if (!send_ctrl(Cmd::SOLVE, static_cast<uint32_t>(q),
                           static_cast<uint32_t>(qd.patch_count), qd.stretch_base, qd.feedback_gain)) {
                verdict = "RE";
                msg = "Failed to send SOLVE";
                run_ok = false;
                kill_child();
                break;
            }
            int r_sol = rx_queue.pop_until(cf, scene_deadline);
            if (r_sol == 0) {
                verdict = "TLE";
                msg = "Timed out on query " + std::to_string(q);
                run_ok = false;
                kill_child();
                break;
            } else if (r_sol < 0 || cf.cmd != static_cast<uint32_t>(Cmd::SOLVED) || cf.seq != static_cast<uint32_t>(q)) {
                classify_bad_reply(r_sol, cf, "query " + std::to_string(q));
                break;
            } else if (rx_queue.has_pending()) {
                verdict = "PROTO";
                msg = "Unsolicited extra control frame queued after query " + std::to_string(q);
                run_ok = false;
                kill_child();
                break;
            }
            std::atomic_thread_fence(std::memory_order_acquire);
            std::memcpy(host_snapshots.data() + static_cast<size_t>(q) * nc,
                        shm.base + layout.off_Z_out, nc * sizeof(float));
            q_evals[static_cast<size_t>(q)].solve_ms =
                std::chrono::duration<double, std::milli>(Clock::now() - t_q_start).count();
            queries_completed = q + 1;
        }
        t_sub_s = std::chrono::duration<double>(Clock::now() - t_scene_start).count();
        if (got_proc_faults && read_linux_proc_faults(pid, faults_end) && faults_end >= faults_start) {
            page_faults_in_window = faults_end - faults_start;
        }
        if (run_ok) {
            if (t_sub_s > time_limit_s) {
                verdict = "TLE";
                msg = "Exceeded scene wall time limit";
                run_ok = false;
                kill_child();
            } else {
                send_ctrl(Cmd::SHUTDOWN, static_cast<uint32_t>(scen.Q));
            }
        }
    }

    ::close(c2s[1]);
    int status = 0;
    struct rusage ru {};
    auto wait_deadline = Clock::now() + std::chrono::milliseconds(1500);
    pid_t wr = 0;
    while (true) {
        wr = ::wait4(pid, &status, WNOHANG, &ru);
        if (wr == pid || (wr < 0 && errno != EINTR)) break;
        if (Clock::now() >= wait_deadline) {
            kill_child();
            while (::wait4(pid, &status, 0, &ru) < 0 && errno == EINTR) {}
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : (WIFSIGNALED(status) ? (128 + WTERMSIG(status)) : -1);
    peak_rss_mb = static_cast<double>(ru.ru_maxrss) / 1024.0;
    peak_commit_mb = peak_rss_mb;
    if (!got_proc_faults) {
        page_faults_in_window = static_cast<uint64_t>(ru.ru_majflt + ru.ru_minflt);
    }
    const bool win_oom_exit = false;

    rx_thread.join();
    diag_thread.join();
    ::close(s2c[0]);
    ::close(diag_p[0]);
#endif

    // Enforce memory limit check (Windows: commit limit; Linux: peak RSS)
#ifdef _WIN32
    const double measured_mem_mb = peak_commit_mb;
#else
    const double measured_mem_mb = peak_rss_mb;
#endif
    if (mem_limit_mb > 0 && (measured_mem_mb > static_cast<double>(mem_limit_mb) || win_oom_exit)) {
        if (run_ok || verdict == "RE") {
            verdict = "MLE";
            msg = "Peak memory exceeded limit (" + std::to_string(measured_mem_mb) + " > " + std::to_string(mem_limit_mb) + " MiB)";
            run_ok = false;
        }
    } else if (run_ok && exit_code != 0) {
        verdict = "RE";
        msg = "Non-zero exit code " + std::to_string(exit_code);
        run_ok = false;
    }

    if (!dump_out_path.empty() && queries_completed == scen.Q) {
        std::ofstream os(dump_out_path, std::ios::binary | std::ios::trunc);
        if (os) {
            write_vec(os, host_snapshots);
        }
    }

    // Evaluate §6.1 four-gate accuracy on private host snapshots (outside scene clock)
    double worst_global = 0.0;
    double worst_p99 = 0.0;
    double worst_max = 0.0;
    if (run_ok) {
        if (has_ref) {
            bool all_pass = true;
            int32_t first_fail_q = -1;
            for (int32_t q = 0; q < scen.Q; ++q) {
                double solve_ms_saved = q_evals[static_cast<size_t>(q)].solve_ms;
                q_evals[static_cast<size_t>(q)] = eval_query_fp64(
                    host_snapshots.data() + static_cast<size_t>(q) * nc,
                    ref.Z_star.data() + static_cast<size_t>(q) * nc,
                    scen.queries[static_cast<size_t>(q)].X.data(),
                    scen.N, scen.C, static_cast<double>(scen.tol)
                );
                q_evals[static_cast<size_t>(q)].solve_ms = solve_ms_saved;
                const auto& qe = q_evals[static_cast<size_t>(q)];
                if (std::isfinite(qe.global_rel)) worst_global = std::max(worst_global, qe.global_rel);
                else worst_global = std::numeric_limits<double>::infinity();
                if (std::isfinite(qe.p99_err)) worst_p99 = std::max(worst_p99, qe.p99_err);
                else worst_p99 = std::numeric_limits<double>::infinity();
                if (std::isfinite(qe.max_err)) worst_max = std::max(worst_max, qe.max_err);
                else worst_max = std::numeric_limits<double>::infinity();
                if (!qe.passed) {
                    all_pass = false;
                    if (first_fail_q < 0) first_fail_q = q;
                }
            }
            if (all_pass) {
                verdict = "AC";
                msg = "All queries passed";
            } else {
                verdict = "WA";
                std::ostringstream oss;
                const auto& fq = q_evals[static_cast<size_t>(first_fail_q)];
                oss << "Query " << first_fail_q << " failed accuracy gates "
                    << "(finite=" << fq.finite_ok
                    << ", global=" << std::scientific << std::setprecision(3) << fq.global_rel
                    << "/" << scen.tol
                    << ", p99=" << fq.p99_err << "/" << (3.5 * scen.tol)
                    << ", max=" << fq.max_err << "/" << (10.0 * scen.tol) << ")";
                msg = oss.str();
            }
        } else {
            verdict = "RUN";
            msg = "Completed without reference check";
        }
    }

    auto fmt_num = [](double v) -> std::string {
        if (!std::isfinite(v)) return "null";
        std::ostringstream oss;
        oss << std::setprecision(10) << v;
        return oss.str();
    };

    std::cout << "{"
              << "\"verdict\":\"" << verdict << "\","
              << "\"msg\":\"" << json_escape(msg) << "\","
              << "\"N\":" << scen.N << ","
              << "\"Dp\":" << scen.Dp << ","
              << "\"C\":" << scen.C << ","
              << "\"Q\":" << scen.Q << ","
              << "\"tol\":" << fmt_num(scen.tol) << ","
              << "\"queries_completed\":" << queries_completed << ","
              << "\"hello_ms\":" << fmt_num(hello_ms) << ","
              << "\"prepare_ms\":" << fmt_num(prepare_ms) << ","
              << "\"t_sub_s\":" << fmt_num(t_sub_s) << ","
              << "\"peak_commit_mb\":" << fmt_num(peak_commit_mb) << ","
              << "\"peak_rss_mb\":" << fmt_num(peak_rss_mb) << ","
              << "\"measured_mem_mb\":" << fmt_num(measured_mem_mb) << ","
              << "\"page_faults_in_window\":" << page_faults_in_window << ","
              << "\"exit_code\":" << exit_code << ","
              << "\"shm_bytes\":" << alloc_shm_bytes << ","
              << "\"topology\":\"" << json_escape(topo_note) << "\","
              << "\"worst_global_rel\":" << fmt_num(worst_global) << ","
              << "\"worst_p99_err\":" << fmt_num(worst_p99) << ","
              << "\"worst_max_err\":" << fmt_num(worst_max) << ","
              << "\"queries\":[";
    for (int32_t q = 0; q < scen.Q; ++q) {
        if (q > 0) std::cout << ",";
        const auto& qe = q_evals[static_cast<size_t>(q)];
        std::cout << "{"
                  << "\"q\":" << q << ","
                  << "\"passed\":" << (qe.passed ? "true" : "false") << ","
                  << "\"finite_ok\":" << (qe.finite_ok ? "true" : "false") << ","
                  << "\"global_rel\":" << fmt_num(qe.global_rel) << ","
                  << "\"p99_err\":" << fmt_num(qe.p99_err) << ","
                  << "\"max_err\":" << fmt_num(qe.max_err) << ","
                  << "\"solve_ms\":" << fmt_num(qe.solve_ms)
                  << "}";
    }
    std::cout << "],"
              << "\"diag_log\":\"" << json_escape(diag_log) << "\""
              << "}\n";

    return 0;
}
