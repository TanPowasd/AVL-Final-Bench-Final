#pragma once
#include <cstdint>
#include <memory>

namespace fmm_q {

struct MediumView {
    int32_t N;          // 节点数
    int32_t Dp;         // 坐标/波矢维数
    int32_t C;          // 通道维数
    float beta;         // 正包络阻尼 > 0
    float sigma;        // 反对称电抗色散刚性系数 >= 0
    float tau;          // 非线性饱和温度尺度 > 0
    float gamma_max;    // 全局非线性耦合上界 (0, 1)
    // 以下所有数组指针均保证首地址 64 字节对齐 (alignas(64))
    const float* P;            // [N * Dp] 行优先
    const float* Omega;        // [N * Dp] 行优先
    const float* Phi;          // [N]
    const float* Length;       // [N], l_i > 0
    const float* Gamma;        // [N], 0 < gamma_i <= gamma_max
    const float* Ks;           // [C * C] 行优先, Ks == Ks^T 且 ||Ks||_2 <= 1
    const float* W;            // [C * C] 行优先, ||W||_2 <= 1
    const float* B;            // [N * C] 行优先
    const float* EnvelopeAxis; // [Dp] 非零方向，按欧氏范数归一化
};

struct PatchView {
    int32_t count;
    const int32_t* node; // [count]，升序且无重复
    const float* P;      // [count * Dp]
    const float* Omega;  // [count * Dp]
    const float* Phi;    // [count]
    const float* Length; // [count]
};

class Solver {
public:
    virtual ~Solver() = default;
    // 应用 patch，按 stretch_base 和 feedback_gain 求解 X，并写入 Z_out [N * C]
    // 契约：X 与 Z_out 均保证 64 字节对齐且互不重叠；严格遵守 num_threads 并发配额
    virtual void solve(const PatchView& patch, float stretch_base, float feedback_gain,
                       const float* X, float* Z_out) = 0;
};

// 预处理阶段计入总耗时。
// - medium 内各指针仅在 create_solver 调用期间有效，如需保留请自行拷贝或压缩重构
// - tol: 本场景要求的交互响应相对误差红线
// - expected_queries: 随后将连续执行的动态查询次数 Q（便于权衡预处理投入）
// - num_threads: 本场景锁定的并发线程配额（注意：请严格按 num_threads 创建线程，
//   切勿使用 std::thread::hardware_concurrency()，否则在绑核沙箱内将引发严重线程超订！）
std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t expected_queries,
                                      int32_t num_threads);

} // namespace fmm_q
