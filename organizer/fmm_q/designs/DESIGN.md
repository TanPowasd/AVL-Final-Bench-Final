# 《FMM?》（`fmm_q`）技术设计规范（v2.8 · 实施评审稿）

本文定义候选题的选手契约、算例生成和评分口径。闭环唯一性与误差界已有推导，§8 记录了小样回归结果。档位表给出候选规格，正式槽位和评分参数通过目标机校准后冻结。

提交路径为 `submissions/fmm_q.cpp`。计划实现于 `organizer/fmm_q/`。

## 1. 选手任务

每场先给出一个紧凑介质，随后依次下发 $Q$ 条查询。每条查询包含局部节点补丁、形变基准 $\lambda_0$、反馈增益 $\kappa$ 和驱动场 $X$。将补丁应用于当前介质，再求这一查询的均衡响应 $Z$。局部补丁跨查询累积，均衡形变由当前查询独立确定。选手可以保留先前查询的计算结果来加速后续求解。

闭环槽位中，局部补丁同时改变双生核和用于读取响应的空间方向。色散矩阵 $K_s$ 既参与均衡方程，也定义反馈读取的通道。反馈把交互响应 $Z-X$ 转化为全局形变，形变再通过包络与节点归一化改变双生核。解必须同时满足介质响应与形变反馈。

```mermaid
flowchart LR
    P[局部节点补丁] --> M[更新后介质]
    M --> K[包络与双生核]
    M --> V[反馈方向]
    X[当前驱动] --> V
    X --> Z[相干与色散均衡]
    S[通道色散矩阵 Ks] --> V
    S --> Z
    K --> Z
    Z --> F[投影交互响应]
    V --> F
    F --> L[全局形变]
    L --> K
```

每场的全部查询通过精度判据后，按端到端加速比计分。候选评测包含 24 场，单场预算为 8 个物理核、1 GiB 和 90 秒。

---

## 2. 数学定义与唯一性

### 2.1 介质快照与相干-色散双生核

每个测试场景给定初始介质 $\mathcal{M} = (N,D_p,C,\beta,\sigma,\tau,\gamma_{\max},P,\Omega,\Phi,L,\Gamma,K_s,W,B,u)$。

| 量 | 含义与取值 |
| :--- | :--- |
| $N,D_p,C$ | 节点数、坐标维数、状态通道数 |
| $P,\Omega\in\mathbb R^{N\times D_p}$ | 节点位置 $p_i$ 与波矢 $\omega_i$ |
| $\Phi\in\mathbb R^N$，$L\in\mathbb R_{>0}^N$ | 节点相位 $\phi_i$ 与长度尺度 $\ell_i$ |
| $\Gamma\in(0,\gamma_{\max}]^N$ | 非线性耦合系数 $\gamma_i$，$0<\gamma_{\max}<1$ |
| $\beta,\sigma,\tau$ | 正包络阻尼 $\beta>0$，色散系数 $\sigma\ge0$，饱和尺度 $\tau>0$。候选覆盖 $\sigma\in[0,7.5]$、$\tau\in[1,4.5]$ |
| $K_s,W\in\mathbb R^{C\times C}$ | 通道色散矩阵和混合矩阵。$K_s=K_s^\top$，且 $\|K_s\|_2,\|W\|_2\le1$ |
| $B\in\mathbb R^{N\times C}$ | 逐节点通道偏置 $b_i$ |
| $u\in\mathbb R^{D_p}$ | 形变轴，按 §4.1 从序列化方向归一化 |

接口以紧凑数组传递介质，空间为 $O(N(D_p+C)+C^2)$。后续方程采用应用当批补丁后的介质。核矩阵由选手按需计算。

对给定形变 $\lambda\in[0,1]$，定义无自环（$a_{ii} = 0,\; \mathcal{C}_{ii} = 0,\; \mathcal{S}_{ii} = 0$）的对称高斯包络 $a_{ij}$、相干核 $\mathcal C$ 和色散核 $\mathcal S$。

$$
h_{ij}=\frac{\|p_j-p_i\|_2^2}{\ell_i^2+\ell_j^2},\qquad
b_{ij}=\frac{\big(u^\top(p_j-p_i)\big)^2}{\ell_i^2+\ell_j^2},\qquad
a_{ij}(\lambda)=e^{-h_{ij}-\lambda b_{ij}}\quad(i\ne j).
$$

$$
\mathcal{C}_{ij} = \frac{a_{ij}}{\sqrt{s_i s_j}}\cos\!\Big(\langle \omega_i, p_j - p_i \rangle + \phi_i - \phi_j\Big) \quad (i \ne j)
$$

$$
\mathcal{S}_{ij} = \frac{a_{ij}}{\sqrt{s_i s_j}}\sin\!\left(\left\langle \frac{\omega_i + \omega_j}{2},\, p_j - p_i \right\rangle + \phi_i - \phi_j\right) \quad (i \ne j)
$$

其中 $d_i(\lambda)=\sum_{j\ne i}a_{ij}(\lambda)$，$s_i(\lambda)=\beta+d_i(\lambda)$。核公式中省略了这些量的 $\lambda$ 下标。

**引理 1（双生核谱界与反对称性）。** 交换 $i,j$ 时，包络不变，色散相位角反号，故 $\mathcal S^\top=-\mathcal S$。设 $x,y\in\mathbb R^N$ 为单位向量，对任一核 $A\in\{\mathcal C,\mathcal S\}$，由三角不等式与 AM–GM 不等式，有

$$
|\langle x,Ay\rangle|
\le \sum_{i\ne j}\frac{a_{ij}|x_i||y_j|}{\sqrt{s_is_j}}
\le \frac12\sum_{i\ne j}a_{ij}\left(\frac{x_i^2}{s_i}+\frac{y_j^2}{s_j}\right)
\le \max_i\frac{d_i}{\beta+d_i}=\eta<1.
$$

因此 $\|\mathcal C\|_2,\|\mathcal S\|_2\le\eta$。

### 2.2 隐式色散-相干均衡方程与后验误差定理

本节固定包络形变，残差记为 $\mathcal F_{X,\lambda}$，以下推导省略 $\lambda$。输入和状态矩阵按节点存行，$x_i,z_i,b_i$ 表示对应行向量。

对每次动态下发的外部驱动场 $X \in \mathbb{R}^{N \times C}$，定义 $O(C)$ 正交不变径向门控 $g_i(X)$、带温度 $\tau$ 的饱和映射 $\psi_\tau$ 与非线性源算子 $\Phi_X : \mathbb{R}^{N \times C} \to \mathbb{R}^{N \times C}$：

$$
g_i(X) = 0.25 + 0.75\,\frac{\|x_i\|_2^2}{C + \|x_i\|_2^2} \in [0.25, 1), \qquad \psi_\tau(u) = \tau\tanh\!\left(\frac{u}{\tau}\right)
$$

$$
\big[\Phi_X(Z)\big]_i = x_i + \gamma_i \, g_i(X) \, \psi_\tau\!\Big([\mathcal{C} Z]_i W^\top + b_i\Big)
$$

定义线性色散算子 $\mathcal{L}(Z) := Z + \sigma\,\mathcal{S} Z K_s$ 与隐式残差算子 $\mathcal{F}_X(Z) := \mathcal{L}(Z) - \Phi_X(Z)$。定形变均衡是下式的唯一解 $Z^*\in\mathbb{R}^{N\times C}$。

$$
Z^* + \sigma\,\mathcal{S} Z^* K_s = \Phi_X(Z^*) \quad \Longleftrightarrow \quad \mathcal{F}_X(Z^*) = 0
$$

**引理 2（定形变唯一解与后验误差界）。**
1. **色散算子等距下界**：因 $\mathcal{S}^\top = -\mathcal{S}$ 且 $K_s^\top = K_s$，对任意 $U \in \mathbb{R}^{N \times C}$，由迹的转置与轮换不变性有
   $$
   \langle U, \mathcal{S} U K_s \rangle_F = \operatorname{tr}(U^\top \mathcal{S} U K_s) = \operatorname{tr}(K_s^\top U^\top \mathcal{S}^\top U) = -\operatorname{tr}(U^\top \mathcal{S} U K_s) = 0
   $$
   故恒有正交勾股恒等式：
   $$
   \|\mathcal{L}(U)\|_F^2 = \|U\|_F^2 + \sigma^2 \|\mathcal{S} U K_s\|_F^2 \in \Big[\|U\|_F^2,\; (1 + \sigma^2\eta^2)\|U\|_F^2\Big]
   $$
   从而对任意 $\sigma \ge 0$，$\mathcal{L}$ 全局可逆且 $\|\mathcal{L}^{-1}(V)\|_F \le \|V\|_F$。
2. **源算子严格压缩**：因 $0 < g_i(X) < 1$、$\psi_\tau'(u) = \operatorname{sech}^2(u/\tau) \in (0, 1]$、$\|\mathcal{C}\|_2 \le \eta < 1$ 且 $\|W\|_2 \le 1$，对任意 $Z, Z' \in \mathbb{R}^{N \times C}$ 有
   $$
   \|\Phi_X(Z) - \Phi_X(Z')\|_F \le \gamma_{\max}\,\|\mathcal{C}(Z - Z')W^\top\|_F \le \rho\,\|Z - Z'\|_F, \qquad \rho := \gamma_{\max}\eta < 1
   $$
3. **唯一性与双侧精确后验界**：复合映射 $Z \mapsto \mathcal{L}^{-1}(\Phi_X(Z))$ 在 $(\mathbb{R}^{N \times C}, \|\cdot\|_F)$ 上为模 $\rho < 1$ 的严格压缩映射，由 Banach 不动点定理知唯一解 $Z^*$ 无条件存在。对任意候选解 $Z \in \mathbb{R}^{N \times C}$，由 $\mathcal{F}_X(Z) = \mathcal{L}(Z - Z^*) - (\Phi_X(Z) - \Phi_X(Z^*))$ 及正逆三角不等式得：
   $$
   \frac{1}{\sqrt{1 + \sigma^2\eta^2} + \rho}\,\|\mathcal{F}_X(Z)\|_F \le \|Z - Z^*\|_F \le \frac{1}{1 - \rho}\,\|\mathcal{F}_X(Z)\|_F
   $$

**显式迭代的可证结论**：令 $G_X(Z)=\Phi_X(Z)-\sigma\mathcal{S}ZK_s$。若工作点 $Z^*$ 的线性化 $DG_X(Z^*)$ 存在模大于 1 的特征值，则该工作点对显式 Picard 局部不稳定。$\sigma\eta$ 是色散项范数的上界，发散速度与实际迭代行为需做对照实验。

由反对称性与源算子压缩性，$\mathcal{F}_X$ 的强单调性下界为 $\mu=1-\rho$，Lipschitz 常数可取 $L=\sqrt{1+\sigma^2\eta^2}+\rho$。因此 $Z\mapsto Z-\alpha\mathcal{F}_X(Z)$ 的全局 Lipschitz 界为 $\sqrt{1-2\alpha\mu+\alpha^2L^2}$。取 $\alpha=\mu/L^2$ 可得 $\sqrt{1-\mu^2/L^2}$。这个保证允许在刚性场景中非常保守。阻尼迭代、短窗 Anderson 与预条件 Newton–Krylov 的实际核调用次数由校准报告给出。

### 2.3 同一查询的形变反馈

用补丁后的居中位置和当前驱动定义响应方向。令 $r_i=u^\top(p_i-\bar p)$，其中 $\bar p$ 为节点位置均值。定义 $V=\operatorname{diag}(r_i)XK_s$、$\widehat V=V/\|V\|_F$。若 $V=0$，取 $\widehat V=0$。令 $S_X=\max(1,\|X\|_F)$。目标输出 $Z^*$ 满足以下两个方程。

$$
\mathcal F_{X,\lambda}(Z^*)=0,\qquad
\lambda=\min\!\left(1,\lambda_0+\kappa\frac{|\langle\widehat V,Z^*-X\rangle_F|}{S_X}\right).
$$

其中 $\lambda_0\in[0,1]$ 且 $\kappa\ge0$。选手输出 $Z^*$，形变由反馈式确定。固定介质查询取 $\lambda_0=\kappa=0$。开环形变取 $\kappa=0$，所以 $\lambda=\lambda_0$。闭环形变取经认证的正增益。居中投影对刚体平移不变，沿轴反向时绝对值消除整体符号变化。局部位置补丁同时改变 $V$、双生核和节点度。$K_s$ 同时决定色散项和反馈所读取的通道。闭环改变长程包络后，全部节点按新度重新归一化，进而改变相干非线性项与色散项。

### 2.4 闭环唯一性与联合误差界

固定补丁、$X$ 和 $\lambda_0$。对每个 $\lambda\in[\lambda_0,1]$，令 $a$ 为该处的包络，$s_i=\beta+\sum_j a_{ij}$，并记 $t_i(\lambda)=\sum_j b_{ij}a_{ij}/s_i$。对角项 $b_{ii}$ 取零。$t_i$ 是指数权重下的均值，权重另含 $b=0$、质量为 $\beta$ 的项，因此 $t_i'(\lambda)=-\operatorname{Var}(b)\le0$。$s_i$ 随 $\lambda$ 非增。令

$$
\eta_0=\max_i\frac{s_i(\lambda_0)-\beta}{s_i(\lambda_0)},\qquad
D=(1+\eta_0)\max_i t_i(\lambda_0).
$$

对任一归一化核 $A$，有 $\partial_\lambda A_{ij}=(-b_{ij}+(t_i+t_j)/2)A_{ij}$。Schur 测试给出 $\|b\odot A\|_2\le\max_i t_i$，而两侧对角缩放项的合计范数至多为 $\eta_0\max_i t_i$。因此两个核导数的谱范数均不超过 $D$。

记 $G_X=\operatorname{diag}(\gamma_i g_i(X))$，$g=\|G_X\|_2$，$w=\|W\|_2$，$k=\|K_s\|_2$。可用这些量的认证上界。固定 $\lambda$ 的残差算子有统一的强单调常数 $\mu=1-gw\eta_0>0$。固定 $\lambda$ 的解记为 $Z_\lambda$，其范数由下式控制。

$$
R=\min\!\left(\|X\|_F+\tau\sqrt{C}\,\|G_X\|_F,\quad
\frac{\|X+G_X\psi_\tau(B)\|_F}{\mu}\right).
$$

第一项来自饱和源项和色散逆算子的非扩张性。第二项来自强单调性与零状态 $Z=0$ 的残差。把 $Z_{\lambda'}$ 代入 $\lambda$ 下的残差，固定形变的误差界给出

$$
\|Z_\lambda-Z_{\lambda'}\|_F\le L_Z|\lambda-\lambda'|,
\qquad L_Z=\frac{DR(\sigma k+gw)}{\mu}.
$$

令 $T(\lambda)$ 为代入 $Z_\lambda$ 后的反馈式右侧。绝对值和截断均为非扩张映射，故 $T$ 的 Lipschitz 常数至多为 $c=\kappa L_Z/S_X$。生成器须为实际序列化后的输入和全部配对对照认证 $c\le0.95$。Banach 定理保证唯一的 $\lambda^*$ 与 $Z^*=Z_{\lambda^*}$。对任意候选 $(Z,\lambda)$，设 $\lambda\in[\lambda_0,1]$，令 $r=\|\mathcal F_{X,\lambda}(Z)\|_F$，$e=|\lambda-f(Z)|$，其中 $f$ 为反馈式右侧。联合误差界为

$$
|\lambda-\lambda^*|\le\frac{e+\kappa r/(S_X\mu)}{1-c},\qquad
\|Z-Z^*\|_F\le\frac r\mu+L_Z|\lambda-\lambda^*|.
$$

---

## 3. 场景生成与验收

### 3.1 介质体制

R1–R8 是生成和校准标签。每种体制各有 A、B、C 三个规模档。表中的结构和瓶颈用于生成与验收，具体参数由 §5.2 的槽位配置给出。

| 体制编号 | 内部代号（不导出） | 介质与动力学构造机理 | 生成时检查的瓶颈 | 可探索的算法 |
| :--- | :--- | :--- | :--- | :--- |
| **R1** | `curved_manifold_dispersive` | 低维弯曲流形（$d_{\text{eff}} \in \{2,3\}$ 非线性嵌入 $\mathbb{R}^{D_p}$）+ 强局部衰减 $\ell_i$ + 中等色散 $\sigma \in [1.5, 3.0]$ | 全维网格稀疏利用率低，需校准显式迭代稳定性 | 非线性/局部切空间降维重排（RCM/Morton）+ 块稀疏双核 $(\tilde{\mathcal{C}}, \tilde{\mathcal{S}})$ + IMEX |
| **R2** | `anisotropic_spectral_lowrank` | 谱快速衰减点云（$d_{\text{eff}} \in \{2,3,4\}$）+ 大 $\ell_i$ 平滑核（100% 稠密）+ 高耦合 $\gamma_{\max} \in [0.88, 0.94]$ | 平滑长程块的实际可压缩性与零对角的精度影响 | 相位复指数拆分 + 随机化 Nyström / Chebyshev 插值压缩至 $O(Nr)$ + 精确对角扣除 |
| **R3** | `multiscale_directional_wave` | 多尺度层次分簇，簇内强近场 + 簇间定向高频波束 $\omega_i$ + 电抗色散 $\sigma \in [2.0, 4.5]$ | 强近场与远场方向性是否同时影响查询 | 近场精确块稀疏 + 远场锥向相位解调低秩（类 Directional FMM / Butterfly） |
| **R4** | `critical_port_hamiltonian` | 强色散刚性 $\sigma \in [4.5, 7.5]$ + 临界耦合 $\gamma_{\max} \in [0.92, 0.96]$ + 宽线性区 $\tau \in [3.0, 4.5]$ + $[W, K_s] \ne 0$ | 显式 Picard 可能失稳，阻尼迭代与短窗 Anderson 的收敛速度需实测 | 对称 $K_s$ 特征分解解耦通道色散 + 压缩代理内层 GMRES/Chebyshev 预条件外层 JFNK |
| **R5** | `chimera_hub_manifold_wave` | **嵌合体 I**：同图内 3%–6% 节点为大尺度 Hub，其余为多条扭曲流形带并借定向中频波跨带耦合 | `if-else` 探针被均值欺骗；纯稀疏因 Hub 稠密十字架爆内存；纯低秩丢流形尖峰 | 自动按行度/尺度分离 Hub 稠密低秩十字架 + 背景流形近场稀疏 + 跨带波束压缩 |
| **R6** | `chimera_cancellation_trap` | **嵌合体 II**：高频驻波干涉使背景净响应相消缩小 $\kappa_{\rm cancel} \in [10, 40]$ 倍（高相消背景区取 $b_i=0$，用 §3.4 的逐节点比值检查相消）+ 局部高 $\gamma_i$ 共振核 | 检查背景相消与低精度近似的误差放大 | 在线估计节点相消放大因子 $\widehat\kappa_{{\rm cancel},i}$，对高敏感行自动收紧秩容差并执行双精度累加/精确残差抛光 |
| **R7** | `chimera_full_singularity` | **嵌合体 III（四重全耦合奇点）**：同图叠加流形近场 + 2% 全局 Hub + 远场定向高频波 + 局部相消区与色散，A 档试配 $\sigma\in[4.0,6.5]$，B/C 档试配 $\sigma\in[2.0,3.2]$、$\gamma_{\max}\in[0.84,0.88]$ | B/C 档检查局部补丁与反馈的交互、收敛及精度 | 代数自动拆解 $\mathcal{C},\mathcal{S} \approx \text{Hub} + \text{Sparse} + \text{DirLowRank}$，充当多级 IMEX-Krylov 预条件子并辅以稀疏残差修正 |
| **R8** | `chimera_incompressible_core` | **嵌合体 IV**：高有效维相干核 + 低秩长程背景 + 大通道 $C \in \{48, 64\}$ + 中度色散（规模控制在 $N \le 24576$） | 盲目建高维树或高秩分解反比直接算更慢；全精度缓存爆 `1024 MiB` 内存 | 快速奇异谱探针识别不可压缩核后，剥离低秩背景并对残差启用融合 `sincos+exp` AVX2/512 分块微核或混合比特量化 + 活跃集收敛冻结 |

### 3.2 查询规则与槽位

| 槽位 | 场数 | 局部补丁 | 形变规则 |
| :--- | ---: | :--- | :--- |
| R3-B/C、R6-B/C | 4 | 各三次 | $\lambda_0=\kappa=0$ |
| R5-C | 1 | 空 | 从第二条查询起采用开环形变，$\kappa=0$ |
| R7-B/C | 2 | 各三次 | 从第二条查询起采用正增益闭环 |
| 其余槽位 | 17 | 空 | $\lambda_0=\kappa=0$ |

首条查询均传空补丁与 $\lambda_0=\kappa=0$。局部补丁槽位将 `q=2..Q` 按顺序分为三个尽量等长的区间，余数优先分配给靠前区间。每区间按种子选一条查询下发补丁。每批替换的节点数取 `ceil(N/512)..max(1, floor(N/128))`，节点编号零起始、严格递增且无重复。一条补丁给出完整的新值 $(p_i,\omega_i,\phi_i,\ell_i)$。宿主语义为整批替换后应用本次反馈规则。跨批可以再次更新同一节点。通道矩阵、偏置、耦合系数与形变轴整场固定。

R3-B/C 使一个小簇跨越原近场分组边界，并改变部分波矢。R6-B/C 只更新相位或波矢，保留包络与相消区偏置约束。R7-B/C 改变少量 Hub 的长度尺度和一组波束节点的参数，其中至少一批含位置变化，以改变 §2.3 的反馈方向。

R5-C 在 $[0,1]$ 内按种子提议序列化的 FP32 基准，要求相邻值相差至少 0.2，整场无重复。R7-B/C 的后续基准在 $[0,0.8]$，增益取正，实际介质与开启反馈的配对介质均须通过 §2.4 的收缩检查。生成参数在正式校准后固化。每一查询只向选手公开当次补丁、基准、增益与 $X$。

生成 R7-B/C 时，匹配沿形变轴 $u$ 的坐标跨度与局部长度尺度 $\ell_i$。生成器可选轴上参考坐标 $v_0$，检查 $M=\max_i|u^\top p_i-v_0|/\ell_i$。由 Cauchy–Schwarz，$b_{ij}\le 2M^2$，可用这一上界预筛极端位置与短尺度组合。通过预筛后仍使用实际 FP32 序列化输入计算 $\max_i t_i(\lambda_0)$、$\mu$ 与 $c$，包括补丁累积状态和带反馈的配对介质。逐槽记录这些量、取得最大值的节点、增益和门禁结果。R7-B/C 首轮使用中等偏高的 $\gamma_{\max}$，R4 保留 $[0.92,0.96]$ 的临界耦合区间。

### 3.3 匿名化、数据和真值

构造器按种子产生候选序列，再施加节点置换、坐标刚体变换、通道正交共轭和统一相位偏移。节点置换同步应用于补丁编号和所有节点数组。坐标旋转同时作用于坐标、波矢与形变轴。通道共轭同步变换 $X,B,W,K_s$，逐分量 $\tanh$ 在旋转后按题面坐标系计算。标签和生成顺序留在评分环境。选手可按输入推断结构。

真值和门槛均基于最终序列化的同一份 FP32 输入，提升至 FP64 评估。检查所有数值有限、形变方向非零、长度为正、$K_s$ 仍对称、$W,K_s$ 的谱范数满足 §2.1，且初始介质和累积补丁满足同一约束。正式生成种子、候选拒绝原因、所用生成器版本和文件哈希记录在私有清单。预算内生成不出合格槽位时输出失败报告，合格后再冻结。

8 个公开匿名标本各覆盖一种体制，其中包含开环与闭环标本，各自使用独立种子。候选规模为 $4096\le N\le8192$。公开标本覆盖五类查询组合：静态介质、纯相位或波矢补丁、位置或尺度补丁、开环形变、局部补丁与闭环形变。局部补丁标本至少包含两批非空更新，至少一个标本在首批后包含一条继承当前介质的空补丁查询，以验证跨查询累积。公开标本用于检验接口和精度，正式隐藏算例及校准数据单独保存。

### 3.4 机制验收

在同一查询上比较不同规则时，使用同一份 $X$ 与序列化参数。每条查询要求 $\|Z^*-X\|_F\ge r_{\min}\|Z^*\|_F$ 且 $\|Z^*-X\|_F>0$。相消查询的 $r_{\min}=0.05$，其余为 $0.20$。生成器在 R6 选取相消背景区 $I$ 并令 $B_I=0$。对 $i\in I$，令 $Y=Z^*W^\top$，用逐通道贡献计算相消比

$$
\kappa_{{\rm cancel},i}=\frac{\|\sum_{j\ne i}|\mathcal C_{ij}|\,|Y_j|\|_2}{\|(\mathcal C Y)_i\|_2+10^{-12}},
$$

其中 $|Y_j|$ 为逐分量绝对值。用该指标检验 §3.1 的相消幅度目标。R6 每槽至少有一次查询达到目标相消，背景区色散项的 Frobenius 范数不超过该区非线性源项范数，且双核 INT8 对照解的全局相对误差超过 $2\,\mathrm{tol}$。对照将每行按其最大绝对值除以 127 定标，采用对称 INT8 并以 ties-to-even 取整，零行保持零。色散核反量化后取反对称部分。对照在相同 $X$ 与介质上求解，用 $g\|W\|_2\|\widetilde{\mathcal C}\|_2<1$ 的认证上界验证定形变唯一性，并用对应的残差界认证量化解，再同正式真值计算误差。对照解无法认证时拒绝候选。

1. **局部更新。** 比较应用当批补丁与跳过当批补丁的真值，保留之前已累积的补丁。两边使用同一基准和增益。有反馈时各自计算闭环解。旧介质解按 §6.1 计算的新场景全局相对误差须至少为 $4\,\mathrm{tol}$。
2. **开环形变。** R5-C 至少三条查询用新旧基准各自求解。旧基准解的新场景全局相对误差须至少为 $4\,\mathrm{tol}$。
3. **闭环反馈。** R7 每槽至少三条查询具有内部均衡 $\lambda_0<\lambda^*<1$，且冻结于 $\lambda_0$ 的解的全局相对误差至少为 $4\,\mathrm{tol}$。用 §2.4 认证的形变区间检查内点条件。每槽至少一条查询在 $\lambda_0$ 求解后只回代一次反馈，再求解所得结果的全局误差超过 $\mathrm{tol}$。
4. **两种机制的交互。** R7 每槽至少选择一条带局部补丁的查询做四组对照。设 $Z_{ab}$ 按本批补丁开关 $a$ 与反馈开关 $b$ 求解。关闭反馈时固定 $\lambda=\lambda_0$。四组共用 $X,\lambda_0$ 与历史补丁，开启反馈的两组采用同一 $\kappa$。要求

   $$
   \frac{\|Z_{11}-Z_{10}-Z_{01}+Z_{00}\|_F}{\|Z_{11}-X\|_F+10^{-12}}\ge\mathrm{tol}.
   $$

第四项抵消两项独立相加的效果，检验补丁是否改变了反馈对响应的影响。增益收缩检查、四组真值、逐查询精度与资源预算均纳入冻结前验收。候选误差证书跨过验收阈值时，提高真值精度后重算，证书仍无法确认则拒绝该候选。

---

## 4. 提交接口与计时协议

### 4.1 选手头文件契约（`include/fmm_q.hpp`）

选手提交单文件 `submissions/fmm_q.cpp`（**严禁定义 `main()`**），实现 `fmm_q::create_solver` 与派生类 `Solver::solve`。`EnvelopeAxis` 是长度为 `Dp` 的非零 FP32 方向，按欧氏范数归一化后得到 $u$。

```cpp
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
    const float* P;      // [N * Dp] 行优先
    const float* Omega;  // [N * Dp] 行优先
    const float* Phi;    // [N]
    const float* Length; // [N], l_i > 0
    const float* Gamma;  // [N], 0 < gamma_i <= gamma_max
    const float* Ks;     // [C * C] 行优先, Ks == Ks^T 且 ||Ks||_2 <= 1
    const float* W;      // [C * C] 行优先, ||W||_2 <= 1
    const float* B;      // [N * C] 行优先
    const float* EnvelopeAxis; // [Dp] 非零方向，按欧氏范数归一化
};

struct PatchView {
    int32_t count;
    const int32_t* node;    // [count]，升序且无重复
    const float* P;        // [count * Dp]
    const float* Omega;    // [count * Dp]
    const float* Phi;      // [count]
    const float* Length;   // [count]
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
```

初始数组仅在 `create_solver` 调用期间有效。补丁数组和 `X` 仅在本次 `solve` 调用期间有效，需跨调用保存的内容由求解器复制。空补丁的 `count=0` 且各指针为空。非空传入数组和输出缓冲区首地址 64 字节对齐。`Z_out` 写满 $N C$ 个有限 FP32 值，按节点行优先排列。`solve` 返回前完成本次输出，求解器内部状态可跨调用保留。

### 4.2 编译与运行边界

选手可用 C++20 标准库、OpenMP、多线程及目标机支持的 SIMD。评测构建候选参数为 `-std=gnu++20 -O3 -march=native -fopenmp -pipe`。提交与评分驱动链接，由评分端加载并运行。编译和运行接入 `AVL_SANDBOX_WRAP`。平台配置、工具链版本和绑核方式随评分环境冻结。共享内存与控制信令是任务输入输出通道。外部文件、网络、额外子进程和超配额线程属于协议违规。

- Windows 运行使用受限 AppContainer 和 Job，为进程树设定 `JOB_OBJECT_LIMIT_AFFINITY`，将可用逻辑处理器掩码限制在选定的八个物理核上。Linux 通过受限 cpuset 约束进程树，既有 `bubblewrap` 沙箱继续负责进程和文件边界。若正式 Linux 配置改用预设进程亲和性加 `bwrap --seccomp`，须在提交代码运行前阻止 `sched_setaffinity` 和 `sched_setattr` 变更，并实测线程和子进程继承限制。
- 沙箱仅透传宿主校验并设置的运行时参数。初始值为 `OMP_NUM_THREADS=8`、`OMP_DYNAMIC=FALSE`、`OMP_MAX_ACTIVE_LEVELS=1`、`OMP_WAIT_POLICY=PASSIVE`、`OMP_STACKSIZE=8M`。Linux 可采用 `MALLOC_ARENA_MAX=2`，并在允许 OpenMP 在线程创建后绑定的 cpuset 配置试用 `OMP_PROC_BIND=close` 和 `OMP_PLACES=cores`。禁止改亲和性的配置关闭 OpenMP 自行绑定。用卡核和嵌套并行探针验证最终配置。
- 评分驱动使用独立的控制描述符或句柄，入口将 `stdout` 转入诊断流。控制帧校验命令和查询序号，普通诊断输出进入有界日志。宿主验证共享区范围、控制帧序列及最终输出。

### 4.3 单场执行顺序

1. 宿主启动选手进程，提供空的共享区与控制通道。按评分配置固定初始共享区大小。宿主提前分配共享区和全部私有输出快照，按页写入初始化并确保预触页未被编译器省略。`HELLO` 启动超时为 500 毫秒，期间共享区无场景输入。
2. 主办方在写入第一份介质前启动单调时钟。写入介质、发送准备信令并等待准备完成。准备完成后，按查询顺序复用输入、补丁和输出槽。
3. 每次先写入当前补丁、形变基准、增益和 $X$，再发送求解信令。收到完成信令后，将输出复制到宿主私有缓冲区，后续用该快照校验。复制第 $Q$ 次输出完成后停止场景计时。宿主仅在需要时写入下一条查询的数据。
4. $T_{\mathrm{sub},k}$ 从首次发送场景数据前计至最后一次输出复制完成。计入预处理、全部查询、信令、输入输出复制与查询间等待。启动握手和宿主的精度计算各自记录。宿主完成最后一次复制或判超时后结束选手进程的本场运行。若场景超出 90 秒、未完成握手、崩溃、违约或超内存，整场计零。

共享区按照已冻结槽位的最大合法序列化尺寸配置。布局用经过溢出检查的尺寸计算，每个非空数组的偏移独立向上对齐到 64 字节，包括 `PatchView` 的 `node`、`P`、`Omega`、`Phi`、`Length`。宿主与驱动检查布局、长度、对齐和顺序。实现回归覆盖 `count=0,1`、最大批量及跨 64 字节边界的批量，并记录宿主计时区间内的缺页。宿主私有缓冲区、正式真值和未来输入留在评分进程。§6.2 的同机时间锚点采用相同的计时起止和查询流程。校准锚点使用单独的看门狗。

---

## 5. 规格与资源

### 5.1 候选资源限制

| 对象 | 预算与口径 |
| :--- | :--- |
| 目标评测机 | 16 核 / 24 GiB，单场景串行执行，固定 8 个物理核给选手和同机参考 |
| 选手进程 | 1 GiB 预算。平台使用的硬限制、峰值统计、映射归属与计量粒度随配置公开并经压力测试 |
| 时间 | 场景求解 90 秒，启动握手 500 毫秒，按 §4.3 计量 |
| FP64 真值生成 | 私有进程峰值预算 <512 MiB，按实际槽位计算活跃向量与缓冲区并实测 |

宿主私有真值和快照计入评测机容量预算。Linux 以提交进程的峰值 RSS（`VmHWM` 或退出时收集的 `ru_maxrss`）判定 1024 MiB 峰值，地址空间保护 `RLIMIT_AS` 初值为 1344 MiB，为虚拟映射和线程栈预留余量。Windows 以 Job 的 1024 MiB 提交内存限制为准，单独记录工作集峰值。使用 MinGW 链接时，主栈预留初值为 16 MiB，OpenMP 线程栈按运行时配置，分别测量其保留量与提交量。边界压力测试记录共享映射的归属、额外进程栈和合法近限分配。最终资源语义随目标平台冻结并公开。

真值求解器以 $q_{\rm chunk}(2m+4)NC\cdot8\le384\,\mathrm{MiB}$ 作为工作向量预检，$m$ 为 Krylov 窗口，$q_{\rm chunk}$ 只合批共享介质与形变的查询。$N=49152,C=64$ 时，一个 FP64 状态占 24 MiB，可从 $q_{\rm chunk}=1,m=6$ 起测。384 MiB 为计划向量上限，其他缓冲和运行时仅在总峰值实测低于 512 MiB 时放行。吞吐报告分别记录官方真值生成、锚点校准和单份提交评测的耗时。

### 5.2 规模与计分参数初值

| 档位 | 节点数，R1–R7 / R8 | 查询次数 $Q$ | 容差 `tol` | 半分加速尺度初值 $c_k$，R1–R7 / R8 |
| :--- | :--- | :--- | :--- | :--- |
| A | 12,288–16,384 / 同范围 | 3–4 | $2\times10^{-4}$ | 12 / 10 |
| B | 24,576–32,768 / 20,480 | 6–10 | $10^{-3}$ | 22 / 10 |
| C | 40,960–49,152 / 24,576 | 8–14 | $2\times10^{-3}$，部分槽位 $3\times10^{-3}$ | 36 / 12 |

R7-C 的容差单独取 $10^{-3}$。私有 `format.json` 逐槽给出 $N,D_p,C,Q,\mathrm{tol},c_k$、参考实现和资源配置。公开配置给出输入范围、资源限制与评分公式。R8 候选 $C\in\{48,64\}$。24 个槽位各选一个通过 §3.4 的实例。每个 R1–R7 的 C 档稠密单核 INT8，或等尺寸的双核 INT4，均需 $N^2$ 字节，约为 1.56–2.25 GiB。其他存储方式按对应槽位规格计算。

---

## 6. 真值与评分

### 6.1 输出判定

记第 $q$ 次查询的**真实非线性交互响应场**为 $\Delta Z^* := Z^* - X \in \mathbb{R}^{N \times C}$，用它归一化全局误差与逐节点误差。定义交互响应行均方根尺度与节点逐行相对误差：

$$
\operatorname{rms}(\Delta Z^*) = \sqrt{\frac{1}{N}\sum_{k=0}^{N-1}\|z_k^* - x_k\|_2^2}, \qquad e_i = \frac{\|z_i - z_i^*\|_2}{\operatorname{rms}(\Delta Z^*) + 10^{-12}}
$$

对场景内**每一次查询** $q \in \{1, \dots, Q\}$，必须**同时满足全部四项条件**方判通过。任一查询未通过则整场计零。

1. **有限值。** 输出 $Z$ 中不含任何 `NaN` 或 `Inf`；
2. **全局交互响应相对误差。** $\dfrac{\|Z - Z^*\|_F}{\|Z^* - X\|_F + 10^{-12}} \le \text{tol}$；
3. **99% 分位误差。** 将 $e_0, \dots, e_{N-1}$ 升序排列为 $e_{(0)} \le e_{(1)} \le \dots \le e_{(N-1)}$，要求 $e_{(\lfloor 0.99(N - 1) \rfloor)} \le 3.5\,\text{tol}$；
4. **最大节点误差。** $\max_{0 \le i < N} e_i \le 10.0\,\text{tol}$。

评分端用私有 FP64 真值做验证，`tol` 取当前槽位配置。闭环查询沿用同一判据，选手输出 $Z$。

### 6.2 真值认证、基准与总分

`oracle_fp64` 按 §3.3 的序列化输入计算真值。开环或固定介质查询用 §2.2 的后验界认证。闭环查询用 §2.4 的联合误差上界认证。两类查询统一要求固定形变残差范数低于响应范数的 $10^{-11}$，并把解误差上界压至响应范数的 $10^{-10}$ 以下。计算候选存储真值 $Z$ 时可用 $\|Z-X\|_F$ 减去解误差上界，作为真实响应范数的下界。真值包含全部查询的 $Z$，私有证书记录闭环形变、收缩界、残差和解误差上界。

`ref_exact` 使用同一输入顺序、线程配额与计时边界作为同机锚点。主路径以 FP32 SIMD 分块评估核、FP64 行累加，用 $K_s$ 谱解耦和可复用的预条件求解定形变问题，闭环采用 §7.3 的保号括区间求根。校准比较没有几何压缩的分块重算和内存允许的核缓存方案，含构建、查询、更新和认证成本，为每槽冻结有效方案与选择依据。锚点按计时精度停机。对实际将输出的 FP32 候选解 $Z$，令 $B_Z$ 为 §2.2 或 §2.4 给出的解误差上界。达到下式便可结束迭代，宿主仍按 §6.1 对输出执行全部精度判据。

$$
B_Z\le 0.25\,\mathrm{tol}\,\bigl(\|Z-X\|_F-B_Z\bigr),\qquad \|Z-X\|_F-B_Z>0.
$$

快速路径的候选残差和导数证书最终须对应题面原始核。用 $\widetilde r$ 表示近似核下的固定形变残差，可代入误差界的真实残差上界为

$$
r\le \widetilde r+\sigma\|(\mathcal S-\widetilde{\mathcal S})ZK_s\|_F
+g\|(\mathcal C-\widetilde{\mathcal C})ZW^\top\|_F.
$$

内层保号和最终停机可用上述项的认证上界或独立 FP64 核扫描，并为累加舍入误差留裕度。精度不足时提升相关核块或用 FP64 复核，耗时一并计入。

停止条件用真实响应范数的下界来保证全局安全裕度。逐节点分位与最大误差继续由宿主独立检查。若校准时逐节点检查失败，收紧该槽位的停止裕度后重新完整测量。锚点可复用相同快照和形变的工作，以及定形变下的精确补丁更新。记录每槽位成功重复测量的中位数为 $T_{\mathrm{ref},k}$。初始看门狗为 1800 秒，正式值和重复次数按目标机实测冻结。锚点无有效测量时该槽位需重新校准。

通过场景 $k$ 时定义

$$
r_k=\frac{T_{\mathrm{ref},k}}{\max(T_{\mathrm{sub},k},10^{-4}\,\mathrm{s})},\qquad
S_k=100\frac{r_k^{p}}{r_k^{p}+c_k^{p}},\qquad p=0.58.
$$

失败场景取 $S_k=0$。总分为 24 个 $S_k$ 的算术平均。$c_k$ 是半分加速比，冻结于槽位配置。以 $c_k=22$ 为例，$r_k=1,22,128$ 分别对应约 14.3、50.0、73.5 分。正式结果附 `PassCount`、通过点几何平均加速比、最大加速比及各体制分项分。选手每场默认测量一次。若快速槽位的重复波动需要多次测量，冻结前为该槽位确定固定重复次数及中位数口径，每轮均启动新进程并用同一查询序列。所有重复须通过精度和资源检查。

---

## 7. 可利用的算法结构

### 7.1 局部更新与相位复用

固定查询的全局形变系数。记 $J$ 为批内变更节点集，$m=|J|$。记 $U^C,U^S$ 为归一化前的余弦核和正弦核，$D=\operatorname{diag}(s^{-1/2})$，则 $A=DUD$。若 $i,j\notin J$，相应的 $\Delta U_{ij}=0$。新旧包络差 $\Delta a$ 也有相同的行列支撑。对 $i\notin J$，$s'_i=s_i+\sum_{j\in J}\Delta a_{ij}$。对 $i\in J$ 重新求整行的 $s'_i$。至多涉及 $2mN-m^2$ 个有序核位置（含对角线）。试点在 $m \le \lfloor N/128\rfloor$ 时，受影响位置不足全部位置的 1.56%。固定特征维度时，生成这些核元素需要 $O(mN)$ 工作量。仅替换相位或波矢的补丁保持 $s'=s$。

令 $H=\operatorname{diag}(\sqrt{s_i/s'_i})$，新归一化核满足

$$
A'=H A H+D'\Delta U D',\qquad D'=\operatorname{diag}((s')^{-1/2}).
$$

因此选手可以复用原有算子表示并施加行列缩放，只重算受更新影响的未归一化核块。固定形变下的局部更新沿用 §2.2 的唯一性和误差界。累积很多更新时，也允许选手自行选择重建时机。

因为缩放后的剩余修正只有变更节点所在的行与列非零，其秩至多为 $2m$。纯相位补丁保持包络与度数。令 $\theta_{ij}^{(C)}$、$\theta_{ij}^{(S)}$ 分别为 §2.1 的余弦、正弦相位。构造两个复指数核 $A_{\mathbb C,ij}^{(d)}=a_{ij}e^{\mathrm i\theta_{ij}^{(d)}}/\sqrt{s_i s_j}$，其中 $d\in\{C,S\}$，对角为零。取 $\mathcal C=\operatorname{Re}A_{\mathbb C}^{(C)}$，$\mathcal S=\operatorname{Im}A_{\mathbb C}^{(S)}$。

纯相位补丁对两者各自施加 $A_{\mathbb C}^{(d)}\mapsto Q_\phi A_{\mathbb C}^{(d)}Q_\phi^*$，其中 $Q_\phi=\operatorname{diag}(e^{\mathrm i\Delta\phi_i})$。任一子块的左右两侧分别乘单位模对角阵，块内复奇异值保持不变。共享同一个复指数核须使所有非零包络位置的两种相位相差 $2\pi$ 的整数倍。全体波矢相同是一个充分条件。

### 7.2 全局参数复用与闭环求解

只要 $b_{ij}>0$，全局形变就会改变 $i,j$ 的包络，即使两个节点均未被局部补丁修改。按两快照的归一化做对角缩放之后，剩余核修正可以满秩。一个例子是沿 $u$ 排列许多相距很远的节点对，同一对内相距一单位，令所有 $\ell_i=1$ 且相位与波矢为零。余弦核的原始差阵趋于由许多可逆 $2\times 2$ 块构成的块对角阵。有限间距足够大时差阵仍可逆，左右乘正归一化对角阵后秩不变。

$\lambda$ 依赖可以作为一维参数展开。以 $\lambda=1$ 为中心，截到 $p$ 阶的包络为

$$
\widetilde a_{ij}(\lambda)=e^{-h_{ij}-b_{ij}}\sum_{k=0}^p
\frac{b_{ij}^k}{k!}(1-\lambda)^k.
$$

截断包络对称且非负。由指数函数的泰勒余项，逐元素误差满足

$$
0\le a_{ij}-\widetilde a_{ij}\le a_{ij}\frac{[(1-\lambda)b_{ij}]^{p+1}}{(p+1)!}.
$$

可以分块共享几何结构和系数基底，并按查询重组归一化与两个核。若用同一截断包络计算近似度数和双核，固定形变的近似方程也有唯一解。闭环近似若需唯一性保证，要对其反馈映射单独认证。输出精度仍按真实核裁定。全局和局部同时发生时，可在同一 $\lambda$ 下做 §7.1 的局部修正。

反馈处于可微区时，联合残差写为 $\mathcal F_{X,f(Z)}(Z)$，其雅可比在固定形变的雅可比上增加一项秩至多为 1 的外积 $\partial_\lambda\mathcal F\,D_Z f$。固定形变求解器可复用作预条件子。用参数展开共享核构造时，内层可以用邻近 $\lambda$ 的解作初值。

### 7.3 闭环外层的保号求根

令 $h(\lambda)=\lambda-T(\lambda)$。反馈映射进入 $[\lambda_0,1]$，所以 $h(\lambda_0)\le0\le h(1)$。对 $\lambda_a<\lambda_b$，由 §2.4 的 $c$-Lipschitz 界，有

$$
(1-c)(\lambda_b-\lambda_a)\le h(\lambda_b)-h(\lambda_a)\le(1+c)(\lambda_b-\lambda_a).
$$

因此 $h$ 严格递增，割线斜率至少为 $0.05$，也覆盖绝对值或截断处的不可微点。$\lambda_0=1$ 时直接在该端点求解。推荐 `oracle_fp64`、`ref_exact` 和公开基线以保号括区间求根作为默认外层，有受保护的 Brent 插值或带二分回退的 Illinois 两种实现选择。先检查端点的求解证书，再用插值选试探值。插值越界或括区间缩短过慢时采用二分。

内层只求得近似解 $Z$ 时，用 $\widehat h=\lambda-f(Z)$ 和固定形变残差 $r=\|\mathcal F_{X,\lambda}(Z)\|_F$ 构造保号区间

$$
h(\lambda)\in[\widehat h-\delta_h,\widehat h+\delta_h],\qquad
\delta_h=\frac{\kappa r}{S_X\mu}.
$$

区间完全位于零的一侧时才更新同侧端点。若覆盖零，先检查当前联合误差证书是否满足所在求解器的停止条件。精度不足时收紧内层残差，再评估该点。5–8 次外层评估是首轮性能目标，逐槽记录含端点的外层评估次数、内层重新求解次数与二分回退次数。正式停机依据为误差证书及评测预算。

---

## 8. 当前证据与实现验收

### 8.1 小规模回归

| 脚本 | 已验证结果 |
| :--- | :--- |
| `check_online_updates.py` | 三个 256 节点介质，各三批局部更新。增量构造与重建的核和解一致。旧介质解的全局误差为容差的 13.40–197.80 倍 |
| `check_global_stretch.py` | 16 节点构造的全局形变修正满秩。三个 128 节点介质共 15 条开环形变查询达到旧参数失效门槛。八阶展开的最大全局相对误差为 $4.31\times10^{-6}$ |
| `check_coupled_feedback.py` | 三个 128 节点双簇介质各测三个基准值。冻结形变误差为容差的 23.37–31.09 倍，一次反馈误差为 1.11–1.56 倍，补丁与反馈交互项为 7.03–9.35 倍。闭环真值用 5–6 次外层评估通过联合证书。9 个 FP32 锚点小样各用 4 次外层评估并通过四项输出判据。追加两组 $N=256,C=24$ 的双簇、Hub 与非零波矢小样，在旧窗口 $\sigma=5.5,6.0$、$\mathrm{tol}=2\times10^{-3}$ 时一次反馈误差为容差的 0.353–0.540 倍，候选窗口 $\sigma=2.2,2.8,3.2$、$\mathrm{tol}=10^{-3}$ 时为 3.580–4.355 倍 |

三个脚本使用 NumPy，可从仓库根目录运行 `python designs/fmm_q/<脚本名>`。

附加的 R7 小样用于比较参数窗口。完整 R7 生成器、正式规模门槛通过率、计时锚点的核评估和耗时、平台资源与控制协议均待 §8.3 实现验收。

### 8.2 实现布局

```text
organizer/fmm_q/
├── README.md                       # 评测操作、物理核拓扑隔离与服务器迁移校准手册
├── config/
│   ├── format.json                 # 24 场景规格、资源限额与逐槽计分参数
│   ├── contestant_readme.md        # 导出至选手包的唯一客观题面（严禁出现禁用词）
│   ├── scoring_v2.json             # 冻结引擎、生成器、ref_exact 与 24 个隐藏测试点 SHA-256
│   └── calibration.json            # 目标评测机硬件拓扑指纹与 ref_exact 同机实测耗时锚点
├── data/
│   ├── include/fmm_q.hpp           # 选手实现接口头文件（64B 对齐契约与线程配额说明）
│   ├── samples/                    # 8 个公开匿名标本（specimen_1..8.bin + FP64 校验真值）
│   └── official/                   # 24 个私有锁定正式测试点与 FP64 真值（绝不导出）
├── engine/
│   ├── common.py                   # 隔离编译、内核锁核参数封装与 C++ 宿主/真值二进制缓存
│   ├── driver.cpp                  # 子进程受测驱动（私有 FD 隔离 + 反转握手 + 64B 对齐分配）
│   ├── host_runner.cpp             # 原生 C++20 宿主计时与文件映射共享内存 + 1B 管道信令驱动
│   ├── generator.py                # 生成、序列化、匿名化与配对验收
│   ├── oracle_fp64.cpp             # 多线程分块 matrix-free + 小批 q_chunk 复用 FP64 精确求解与校验器（内存 <512 MiB）
│   ├── runner.py                   # 严格单场景串行调度（scene_jobs=1，防 L3/带宽互抢）与报告汇总
│   └── metric.py                   # 交互响应四重误差红线与奇点折算曲线
├── agents/
│   ├── starter.cpp                 # 极简可编译起步模板（清晰标量外层压缩 + 内层 CGNR 实现）
│   ├── baselines/
│   │   └── imex_cgnr_omp.cpp       # 公开多线程分块基线（随选手包分发供本地 spar 对比）
│   ├── reference/
│   │   ├── ref_exact.cpp           # 私有 SIMD 分块锚点，含近似核误差认证和闭环求根
│   │   ├── ref_dense_simd.cpp      # 私有无盲结构发现强工程守门员（SIMD、低比特缓存/重算与迭代求解）
│   │   └── ref_strong.cpp          # 私有强算法参考实现（三路嵌合分解 + 预条件 JFNK + 相消抛光，核验八体制天花板）
│   └── submissions/                # 自动分发接收目录
├── scripts/
│   ├── build_samples.py            # 生成 8 个公开匿名标本及 FP64 校验参考
│   ├── build_official.py           # 生成 24 个私有隐藏正式测试集并锁入 scoring_v2.json
│   ├── calibrate_machine.py        # 服务器迁移一键绑核实测 ref_exact 并生成 calibration.json
│   ├── spar.py                     # 选手本地自测工具（跑匿名标本 + 精度体检 + 对比公开基线）
│   ├── score.py                    # 正式评分入口
│   └── pack_contestant.py          # 显式 PUBLIC_MAP 白名单导出纯净选手包（支持跳过大文件环境变量）
└── tests/
    └── test_fmm_q.py               # 公式、接口、计时、误差判定与导出回归
```

### 8.3 同机校准与冻结

1. 先实现同一条选手调用路径，覆盖固定介质、局部累积补丁、开环形变与闭环形变。验证 FP32 序列化一致性、真值证书、宿主计时故障路径与内存计量。正式机的提交沙箱与公开自测分别执行各自的环境检查。
2. 优先对 R7 做 $N=4096,8192,16384,32768$ 阶梯预检，再检验 R7-C 正式候选规模。逐级记录 $\max_{i,j}b_{ij}$ 或其认证上界、$\max_i t_i(\lambda_0)$、$\mu$、$c$、形变区间、冻结形变误差、一次反馈误差与补丁交互项。每级检查 $c\le0.95$ 与一次反馈超差能否同时达标。若合格率偏低，优先调整轴向尺度匹配和驱动方向，并保留导致拒绝的诊断量。对各正式槽位运行真值和 §3.4 的配对验收。分块真值生成可共享完全相同的介质和形变。按实际向量字节数控制活跃查询与 Krylov 窗口，实测峰值低于 512 MiB。超出预算时缩小批量或窗口，重新验证证书。
3. 交替运行 `ref_exact`、无结构的 `ref_dense_simd` 和结构化 `ref_strong`。比较通过率、准备和查询总耗时、峰值内存、核调用次数及重复波动。局部补丁做整批重建与增量维护对照。闭环做每次形变重建与参数复用对照，两组共享内层求解器和误差标准。局部试点目标为增量参考六槽全过，至少四槽达到 1.25 倍加速。闭环复用目标为两个闭环槽全过，记录相对重建的耗时。
4. 对通过的无结构参考测 $r_k^{\rm dense}=T_{{\rm ref},k}/T_{{\rm dense},k}$，按 §6.2 的计时下限一致处理。用 $\max(c_k^{\rm initial},3.2r_k^{\rm dense})$ 作为通过槽位的初始校准值，再对 24 槽实际计分。因 $100/(1+3.2^{0.58})\approx33.7$，单槽界无法推出 25 分的整套目标，须同时检查实测的无结构参考总分低于 25 和结构化参考各体制中 65 分的可达性。出现冲突时先复查锚点算法、缓存与认证开销、守门员通过率和场景区分度。保留初始限时 1800 秒和实际校准时间的报告。目标机实测通过后冻结槽位、$c_k$、锚点、工具链、引擎、输入与真值哈希。
5. 经正式接入后，统一评分、启动检查与打包脚本识别 `.cpp` 提交和独立 C++ 驱动。公开工作区导出公开配置、头文件、选手说明、模板、公开基线、自测工具与公开标本。私有门槛对照、正式数据、真值与参考实现留在评分环境。执行临时导出、自测和全量回归后再确认发布。
