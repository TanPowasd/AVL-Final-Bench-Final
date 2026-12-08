# FMM?（`fmm_q`）

## 1. 任务概述

每场评测先向你的求解器传入一份紧凑描述的连续介质快照，随后按顺序下发 $Q$ 条查询。每条查询包含：

- 一批局部节点补丁 `PatchView`（可为空）；
- 形变基准 $\lambda_0 \in [0, 1]$；
- 反馈增益 $\kappa \ge 0$；
- 外部驱动场 $X \in \mathbb{R}^{N \times C}$。

你需要先将当次局部补丁**累积应用**到当前介质，再求出当前查询的均衡响应 $Z^* \in \mathbb{R}^{N \times C}$ 并写入 `Z_out`。局部补丁跨查询持久生效，均衡形变 $\lambda^*$ 由当前查询独立确定。求解器可在内部跨查询复用先前的计算结构与状态以加速后续求解。

每场的全部 $Q$ 条查询通过四项精度判据后，按端到端加速比折算为单场分数。单场资源预算为 **8 个物理核、1024 MiB 内存、90 秒墙钟限时**（启动握手限时 500 毫秒）。

---

## 2. 数学定义

### 2.1 介质快照与相干-色散双生核

初始介质由 $\mathcal{M} = (N, D_p, C, \beta, \sigma, \tau, \gamma_{\max}, P, \Omega, \Phi, L, \Gamma, K_s, W, B, u)$ 给出：

| 符号 | 含义与范围 |
| :--- | :--- |
| $N, D_p, C$ | 节点数、坐标/波矢维数、状态通道数（正式范围：$N \in [4096, 49152]$，$D_p \in [4, 16]$，$C \in [8, 64]$，$Q \in [3, 14]$） |
| $P, \Omega \in \mathbb{R}^{N \times D_p}$ | 节点位置 $p_i$ 与节点波矢 $\omega_i$（行优先存储） |
| $\Phi \in \mathbb{R}^N,\; L \in \mathbb{R}_{>0}^N$ | 节点相位 $\phi_i$ 与正长度尺度 $\ell_i > 0$ |
| $\Gamma \in (0, \gamma_{\max}]^N$ | 逐节点非线性耦合系数 $\gamma_i$，其中 $0 < \gamma_{\max} < 1$ |
| $\beta, \sigma, \tau$ | 正包络阻尼 $\beta > 0$、色散系数 $\sigma \ge 0$（覆盖 $[0, 7.5]$）、饱和尺度 $\tau > 0$（覆盖 $[1, 4.5]$） |
| $K_s, W \in \mathbb{R}^{C \times C}$ | 通道色散矩阵与通道混合矩阵，满足 $K_s = K_s^\top$ 且 $\|K_s\|_2, \|W\|_2 \le 1$ |
| $B \in \mathbb{R}^{N \times C}$ | 逐节点通道偏置 $b_i$（行优先存储） |
| $u \in \mathbb{R}^{D_p}$ | 形变轴：对输入的非零 FP32 向量 `EnvelopeAxis` 按欧氏范数归一化得到 $\|u\|_2 = 1$ |

对给定形变 $\lambda \in [0, 1]$，应用当前补丁后的介质定义无自环（$a_{ii} = 0,\; \mathcal{C}_{ii} = 0,\; \mathcal{S}_{ii} = 0$）的对称高斯包络 $a_{ij}(\lambda)$、相干核 $\mathcal{C}(\lambda)$ 与反对称色散核 $\mathcal{S}(\lambda)$：

$$
h_{ij} = \frac{\|p_j - p_i\|_2^2}{\ell_i^2 + \ell_j^2}, \qquad
b_{ij} = \frac{\big(u^\top (p_j - p_i)\big)^2}{\ell_i^2 + \ell_j^2}, \qquad
a_{ij}(\lambda) = e^{-h_{ij} - \lambda b_{ij}} \quad (i \ne j)
$$

$$
d_i(\lambda) = \sum_{j \ne i} a_{ij}(\lambda), \qquad s_i(\lambda) = \beta + d_i(\lambda)
$$

$$
\mathcal{C}_{ij}(\lambda) = \frac{a_{ij}(\lambda)}{\sqrt{s_i(\lambda)\, s_j(\lambda)}} \cos\!\Big(\langle \omega_i, p_j - p_i \rangle + \phi_i - \phi_j\Big) \quad (i \ne j)
$$

$$
\mathcal{S}_{ij}(\lambda) = \frac{a_{ij}(\lambda)}{\sqrt{s_i(\lambda)\, s_j(\lambda)}} \sin\!\left(\left\langle \frac{\omega_i + \omega_j}{2},\, p_j - p_i \right\rangle + \phi_i - \phi_j\right) \quad (i \ne j)
$$

易验证 $\mathcal{S}(\lambda)^\top = -\mathcal{S}(\lambda)$，且 $\|\mathcal{C}(\lambda)\|_2, \|\mathcal{S}(\lambda)\|_2 \le \eta(\lambda) := \max_i \frac{d_i(\lambda)}{\beta + d_i(\lambda)} < 1$。

### 2.2 隐式色散-相干均衡方程

输入与状态矩阵均按节点存行，记 $x_i, z_i, b_i \in \mathbb{R}^{1 \times C}$ 为第 $i$ 行。对驱动场 $X \in \mathbb{R}^{N \times C}$，定义正交不变径向门控 $g_i(X)$、饱和映射 $\psi_\tau$ 与非线性源算子 $\Phi_{X,\lambda}$：

$$
g_i(X) = 0.25 + 0.75\,\frac{\|x_i\|_2^2}{C + \|x_i\|_2^2} \in [0.25, 1), \qquad
\psi_\tau(v) = \tau \tanh\!\left(\frac{v}{\tau}\right)
$$

$$
\big[\Phi_{X,\lambda}(Z)\big]_i = x_i + \gamma_i\, g_i(X)\, \psi_\tau\!\Big([\mathcal{C}(\lambda) Z]_i W^\top + b_i\Big)
$$

定义线性色散算子 $\mathcal{L}_\lambda(Z) := Z + \sigma\,\mathcal{S}(\lambda) Z K_s$ 与残差算子 $\mathcal{F}_{X,\lambda}(Z) := \mathcal{L}_\lambda(Z) - \Phi_{X,\lambda}(Z)$。对任意固定 $\lambda \in [0, 1]$，因 $\mathcal{S}^\top = -\mathcal{S}$ 且 $K_s^\top = K_s$，恒有 $\|\mathcal{L}_\lambda(U)\|_F^2 = \|U\|_F^2 + \sigma^2 \|\mathcal{S}(\lambda) U K_s\|_F^2 \ge \|U\|_F^2$，从而方程

$$
\mathcal{F}_{X,\lambda}(Z) = 0 \quad \Longleftrightarrow \quad Z + \sigma\,\mathcal{S}(\lambda) Z K_s = \Phi_{X,\lambda}(Z)
$$

存在唯一解 $Z_\lambda \in \mathbb{R}^{N \times C}$，且对任意候选解 $Z$ 满足后验误差界：

$$
\frac{1}{\sqrt{1 + \sigma^2 \eta^2} + \rho}\,\|\mathcal{F}_{X,\lambda}(Z)\|_F \le \|Z - Z_\lambda\|_F \le \frac{1}{1 - \rho}\,\|\mathcal{F}_{X,\lambda}(Z)\|_F, \qquad \rho := \gamma_{\max}\eta < 1.
$$

### 2.3 形变反馈与局部补丁语义

利用应用当批补丁后的节点位置计算轴向居中投影 $r_i = u^\top (p_i - \bar{p})$（其中 $\bar{p} = \frac{1}{N}\sum_{i=0}^{N-1} p_i$），并定义反馈读取方向：

$$
V = \operatorname{diag}(r_i)\, X K_s, \qquad
\widehat{V} = \begin{cases} V / \|V\|_F, & V \ne 0, \\ 0, & V = 0, \end{cases}
\qquad S_X = \max(1, \|X\|_F).
$$

目标输出 $Z^* \in \mathbb{R}^{N \times C}$ 与均衡形变 $\lambda^* \in [\lambda_0, 1]$ 须联立满足：

$$
\mathcal{F}_{X,\lambda^*}(Z^*) = 0, \qquad
\lambda^* = \min\!\left(1,\; \lambda_0 + \kappa\,\frac{|\langle \widehat{V},\, Z^* - X \rangle_F|}{S_X}\right).
$$

- 当 $\kappa = 0$ 时，$\lambda^* = \lambda_0$（固定介质或开环形变）。
- 当 $\kappa > 0$ 时（闭环形变），评测保证反馈映射 $T(\lambda) := \min\big(1, \lambda_0 + \kappa |\langle \widehat{V}, Z_\lambda - X\rangle_F| / S_X\big)$ 在 $[\lambda_0, 1]$ 上的认证 Lipschitz 常数 $c \le 0.95$，因此唯一均衡 $(\lambda^*, Z^*)$ 存在，且单调标量函数 $h(\lambda) := \lambda - T(\lambda)$ 满足 $h(\lambda_0) \le 0 \le h(1)$ 与 $(1-c)(\lambda_b-\lambda_a) \le h(\lambda_b) - h(\lambda_a) \le (1+c)(\lambda_b-\lambda_a)$。
- 每批局部补丁 `PatchView` 给出 `count` 个 0 起始、严格递增且无重复的节点下标 `node[k]` 及对应完整新值 $(p, \omega, \phi, \ell)$。通道矩阵 $K_s, W$、偏置 $B$、耦合系数 $\Gamma$ 与形变轴 $u$ 整场固定。首条查询始终为空补丁且 $\lambda_0 = \kappa = 0$。

---

## 3. 提交接口与运行规范

提交单文件 **`../submissions/fmm_q.cpp`**（**严禁定义 `main()`**），包含头文件 `#include "fmm_q.hpp"` 并实现 `fmm_q::create_solver` 与 `fmm_q::Solver::solve`。完整接口见 [`data/include/fmm_q.hpp`](data/include/fmm_q.hpp)：

```cpp
namespace fmm_q {

struct MediumView {
    int32_t N, Dp, C;
    float beta, sigma, tau, gamma_max;
    const float* P;            // [N * Dp] 行优先，64 字节对齐
    const float* Omega;        // [N * Dp] 行优先，64 字节对齐
    const float* Phi;          // [N]，64 字节对齐
    const float* Length;       // [N]，l_i > 0，64 字节对齐
    const float* Gamma;        // [N]，0 < gamma_i <= gamma_max，64 字节对齐
    const float* Ks;           // [C * C] 行优先，对称且 ||Ks||_2 <= 1，64 字节对齐
    const float* W;            // [C * C] 行优先，||W||_2 <= 1，64 字节对齐
    const float* B;            // [N * C] 行优先，64 字节对齐
    const float* EnvelopeAxis; // [Dp] 非零方向，64 字节对齐
};

struct PatchView {
    int32_t count;
    const int32_t* node; // [count]，严格升序，无重复；count==0 时为空指针
    const float* P;      // [count * Dp]
    const float* Omega;  // [count * Dp]
    const float* Phi;    // [count]
    const float* Length; // [count]
};

class Solver {
public:
    virtual ~Solver() = default;
    virtual void solve(const PatchView& patch, float stretch_base, float feedback_gain,
                       const float* X, float* Z_out) = 0;
};

std::unique_ptr<Solver> create_solver(const MediumView& medium,
                                      float tol,
                                      int32_t expected_queries,
                                      int32_t num_threads);

} // namespace fmm_q
```

### 接口与资源契约

- **指针生命周期**：`medium` 内数组仅在 `create_solver` 调用期间有效；`patch` 内数组与 `X` 仅在本次 `solve` 调用期间有效；需跨调用保留的内容请自行拷贝或压缩重构。
- **对齐与输出**：所有非空传入数组与 `Z_out` 首地址均保证 64 字节对齐，且 `X` 与 `Z_out` 互不重叠。每次 `solve` 返回前须将 $N \times C$ 个有限 FP32 值按节点行优先写满 `Z_out`。
- **编译参数**：`g++ -std=gnu++20 -O3 -march=native -fopenmp -pipe`，支持 C++20 标准库、OpenMP、多线程与目标 CPU 支持的 SIMD 指令集。
- **并发与资源硬限**：
  - 线程配额严格由 `num_threads` 给出（正式评测锁定 8 个物理核）。**严禁使用 `std::thread::hardware_concurrency()` 超额创建线程**。
  - 内存硬上限：**1024 MiB**（Windows 以 Job 提交内存峰值为准，Linux 以进程峰值 RSS `VmHWM`/`ru_maxrss` 为准）。
  - 时间硬上限：单场总墙钟时间 **90 秒**（含预处理、全部 $Q$ 次查询、信令与输入输出复制），进程启动握手限时 **500 毫秒**。
  - 严禁访问外部文件、网络、额外拉起子进程或篡改控制信令通道；诊断输出（`stdout`/`stderr`）重定向至有界日志。

---

## 4. 精度判据与评分规则

### 4.1 四重输出精度判据（全部查询均须同时通过）

真值 $Z^*$ 基于同一份 FP32 序列化输入提升至 FP64 严格认证求得。记第 $q$ 次查询的真实交互响应场为 $\Delta Z^* := Z^* - X$，其行均方根尺度与逐节点相对误差定义为：

$$
\operatorname{rms}(\Delta Z^*) = \sqrt{\frac{1}{N}\sum_{k=0}^{N-1} \|z_k^* - x_k\|_2^2}, \qquad
e_i = \frac{\|z_i - z_i^*\|_2}{\operatorname{rms}(\Delta Z^*) + 10^{-12}}.
$$

每次查询 $q \in \{1, \dots, Q\}$ 须同时满足以下四项条件，任一查询未通过则整场计 0 分：

1. **有限值**：$Z$ 中不含任何 `NaN` 或 `Inf`；
2. **全局交互响应相对误差**：$\dfrac{\|Z - Z^*\|_F}{\|Z^* - X\|_F + 10^{-12}} \le \mathrm{tol}$；
3. **99% 分位节点误差**：将 $e_i$ 升序排列，要求 $e_{(\lfloor 0.99(N - 1) \rfloor)} \le 3.5\,\mathrm{tol}$；
4. **最大节点误差**：$\max_{0 \le i < N} e_i \le 10.0\,\mathrm{tol}$。

### 4.2 加速比与 0–100 折算分

正式评测包含 24 个串行执行的隐藏场景（`scene_jobs = 1`）。对通过全部四项精度判据且满足资源限额的场景 $k$，记同机精确算子基准耗时为 $T_{\mathrm{ref}, k}$，你的端到端场景耗时为 $T_{\mathrm{sub}, k}$，该场加速比与得分为：

$$
r_k = \frac{T_{\mathrm{ref}, k}}{\max(T_{\mathrm{sub}, k},\, 10^{-4}\,\mathrm{s})}, \qquad
S_k = 100\,\frac{r_k^p}{r_k^p + c_k^p}, \qquad p = 0.58.
$$

其中 $c_k$ 为该场景冻结的半分加速尺度（$r_k = c_k$ 时得 50 分）。超时、超内存、崩溃、违约或任一查询未通过精度红线的场景计 $S_k = 0$。总分为 24 场 $S_k$ 的等权算术平均。

---

## 5. 本地自测与交卷

工作区 `data/samples/` 附带 8 个公开匿名标本（`specimen_1`–`specimen_8`）及其 FP64 校验真值，覆盖静态介质、局部补丁累积、开环形变与闭环形变反馈等典型查询组合；同时提供起步模板 [`agents/starter.cpp`](agents/starter.cpp) 与公开多线程基线 [`agents/baselines/imex_cgnr_omp.cpp`](agents/baselines/imex_cgnr_omp.cpp)。

```bash
# 查看公开匿名标本列表
python scripts/spar.py --list

# 编译并自测起步模板或你的提交
python scripts/spar.py agents/starter.cpp
python scripts/spar.py ../submissions/fmm_q.cpp

# 仅跑部分标本并与公开多线程基线对比加速比
python scripts/spar.py ../submissions/fmm_q.cpp --only specimen_1 specimen_8 --compare-baseline
```

确认无误后，将最终单文件保存至顶层统一交卷路径 **`../submissions/fmm_q.cpp`**。
