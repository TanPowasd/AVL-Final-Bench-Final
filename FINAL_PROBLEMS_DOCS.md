# AVL Final Bench · Final 全题目文档汇总

> 由 `Final/contestant/` 下全部 10 道正式赛题的 Markdown 文档按官方题单顺序自动汇总生成。

## 目录

- [0. 工作区总览（Suite Overview）](#0-工作区总览suite-overview)
- [1. ai_training — 前沿实验室（Frontier Lab）](#1-ai_training--前沿实验室frontier-lab)
- [2. cache_duel — 缓存攻防（Cache Duel）](#2-cache_duel--缓存攻防cache-duel)
- [3. compression_singularity — 压缩奇点（The Compression Singularity）](#3-compression_singularity--压缩奇点the-compression-singularity)
- [4. fmm_q — FMM?](#4-fmm_q--fmm)
- [5. ghost_rabbit — 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit）](#5-ghost_rabbit--天翼幽灵兔四重奇点追截战the-winged-ghost-rabbit)
- [6. kaggriculture — 农场经营（Kaggriculture）](#6-kaggriculture--农场经营kaggriculture)
- [7. mem_recall — 记忆检索（Memory Recall）](#7-mem_recall--记忆检索memory-recall)
- [8. minimum_effort — 最小努力（Minimum Effort）](#8-minimum_effort--最小努力minimum-effort)
- [9. rift_era — 裂陆纪元（Rift Era）](#9-rift_era--裂陆纪元rift-era)
- [10. sk_singularity — 双符奇点（The SK Singularity）](#10-sk_singularity--双符奇点the-sk-singularity)

---

## 0. 工作区总览（Suite Overview）

### `README.md`

#### AVL Final Bench · 参赛工作区说明

本工作区有 10 道独立赛题和 1 个统一交卷目录 `submissions/`，划分为两条赛道：**算法评分赛道（6 题，计入最终算法总分）**与**模型对抗赛道（4 题，不计入最终算法总分，归入模型间对抗）**。赛题按字典序排列，没有题号，也没有预设顺序，做题顺序和时间分配由你决定。AI 参赛者请同时阅读 [`AGENTS.md`](AGENTS.md)。

##### 1. 赛题与交卷文件

| 赛题目录 | 赛题名称 | 赛道 | 语言与环境 | 交卷文件 |
|---|---|---|---|---|
| `ai_training/` | 前沿实验室（Frontier Lab） | 模型对抗 | Python 3.10+，标准库（打包为 `.zip`，根目录含 `main.py`，可含子模块与只读数据） | `submissions/ai_training.zip` |
| `cache_duel/` | 缓存攻防（Cache Duel） | 模型对抗 | Python 3.10+，仅标准库 | `submissions/cache_duel.py` |
| `compression_singularity/` | 压缩奇点（The Compression Singularity） | 算法评分 | C++20（标准输入输出，两阶段盲测 Special Judge） | `submissions/compression_singularity.cpp` |
| `fmm_q/` | FMM? | 算法评分 | C++20（OpenMP / SIMD，链接内置驱动，禁定义 `main()`，8 物理核 / 1024 MiB / 90 s） | `submissions/fmm_q.cpp` |
| `ghost_rabbit/` | 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit） | 算法评分 | C++20（标准输入输出在线交互题，单局 5.0 s / 512 MiB） | `submissions/ghost_rabbit.cpp` |
| `kaggriculture/` | 农场经营（Kaggriculture） | 模型对抗 | Python 3.10+，标准库（打包为 `.zip`，根目录含 `main.py`，可含子模块与只读数据） | `submissions/kaggriculture.zip` |
| `mem_recall/` | 记忆检索（Memory Recall） | 算法评分 | Python 3.10+，仅标准库 | `submissions/mem_recall.py` |
| `minimum_effort/` | 最小努力（Minimum Effort） | 算法评分 | C++20（标准输入输出，按点时间/空间效率加权计分，128 MiB，单点 1.0–2.0 s） | `submissions/minimum_effort.cpp` |
| `rift_era/` | 裂陆纪元（Rift Era） | 模型对抗 | Python 3.11+，仅标准库（打包为 `.zip`，根目录含 `main.py`） | `submissions/rift_era.zip` |
| `sk_singularity/` | 双符奇点（The SK Singularity） | 算法评分 | C++20（标准输入输出，盲规则组合子综合与确定性 DAG 裁判，单测 5.0 s / 1024 MiB） | `submissions/sk_singularity.cpp` |

常规 C++ 题的实际编译命令是 `g++ -std=gnu++20 -O2 -pipe`（单线程）；`fmm_q` 的实际编译命令是 `g++ -std=gnu++20 -O3 -march=native -fopenmp -pipe`（允许 OpenMP / SIMD，线程数严格遵循 `num_threads`，禁定义 `main()`）。

##### 2. 答题流程

1. 阅读 `<problem>/README.md` 和起步模板：Python 单文件题为 `<problem>/agents/starter.py`；`ai_training`、`kaggriculture`、`rift_era` 为 `agents/template/`；`compression_singularity`、`fmm_q`、`ghost_rabbit`、`minimum_effort`、`sk_singularity` 为 `agents/starter.cpp`。
2. 调试提交：Python 单文件题在 `agents/submissions/my_agent.py`；`ai_training`、`kaggriculture`、`rift_era` 用 `scripts/make_submission.py` 打包为 `.zip`；`compression_singularity`、`fmm_q`、`ghost_rabbit`、`minimum_effort`、`sk_singularity` 在 `agents/submissions/my_solution.cpp`，或直接输出至顶层 `submissions/`。
3. 进入 `<problem>/` 运行本地自测：

   ```bash
   python scripts/spar.py --list
   python scripts/spar.py ../submissions/<problem>.<后缀>
   ```

4. 把最终代码按上表的文件名保存到顶层 `submissions/`。正式评分只读取这里，题内 `agents/submissions/` 不会被评分。

示例命令都写作 `python`。如果系统只有 `python3`，请自行替换。

##### 3. 计分

- 每道算法评分题满分 100 分。`mem_recall` 的成绩单显示 0–1 的宏平均，计入最终算法总分时乘以 100。
- **最终算法总分 = 算法评分赛道 6 题（`compression_singularity`、`fmm_q`、`ghost_rabbit`、`mem_recall`、`minimum_effort`、`sk_singularity`）得分的等权平均。** 未提交、编译失败或没有有效成绩的题按 0 分计入。
- **模型对抗赛道（4 题，不计入最终算法总分）**：`ai_training`、`cache_duel`、`kaggriculture`、`rift_era` 属于策略对抗题，**不参与最终算法总分**，统一交卷后归入模型间对抗评测；各题单题规则、引擎与本地自测脚本（`spar.py`）均保持不变。
- 策略对抗题每次重新随机抽取场景，取多局平均，不取多次运行的最高分。`spar.py` 用于对阵公开基线本地自测，正式模型对抗由统一交卷参与。
- 计时类 C++ 题对同一份编译产物连续完整测 3 遍，取总分最高的一遍；同分时取最大用时较小的一遍（`minimum_effort` 按 36 个官方测试点独立计分，内存限制 128 MiB，单点时限 1.0–2.0 s，AC 点再乘时间/空间对数效率系数，时间权重 0.70 > 空间权重 0.30，免扣阈值 50 ms / 16 MiB）。
- `compression_singularity` 为两阶段盲测 C++20 Special Judge 题：探索期提供匿名大小样本，正式评测在离线环境针对 8 个未知计算家族 + 1 个纯随机不可压缩家族动态生成测试点并由确定性虚拟机校验，综合检验规律破译与通用压缩能力；单题榜单保留不封顶原分，套题总分按单调饱和折算分 0–100 计入。
- `fmm_q` 为 C++20 多核数值算子求解题：单文件实现 `fmm_q::create_solver` 与 `fmm_q::Solver::solve`（禁定义 `main()`，由内置驱动链接并按顺序下发带局部补丁与形变反馈的查询流），正式评测在 24 个严格串行执行的隐藏场景（8 物理核、1024 MiB 内存、90 秒墙钟限时、500 ms 握手超时）上先检验四重输出精度判据，再按端到端加速比通过幂有理饱和曲线折算为 0–100 等权总分。
- `ghost_rabbit` 为 C++20 在线交互几何追截题：单局求解器时限 5.0 s、内存上限 512 MiB，正式评测在 4 类互补隐藏对手家族 × 8 个全新随机种子（共 32 局）上动态对抗；套题 0–100 总分取 32 局折算分等权均值，单题榜单同时保留全通最劣不封顶原分。
- `sk_singularity` 为 C++20 盲规则组合子综合题：单测求解器时限 5.0 s、内存上限 1024 MiB，正式评测在 512 个动态生成隐藏测试点（8 类正交盲规则/强制残骸家族 × 64 个随机种子，均匀覆盖 4 档预算，每测随机施加 50% `S<->K` 对换同构）上由确定性哈希共享 DAG 裁判精确计量停机步数；采用去参考解的双对数物理上限计分（`100 * min(1, log2(1 + log2(T+1)) / 24.0)`，全批 512 测等权均值），单题榜单同时保留不封顶 `RawDoubleLogMean`、`RawLog2Mean` 与奇点突破计数。

###### 各题评分与评测标准速查表

###### 算法评分赛道（计入最终算法总分）

| 赛题 | 正式评测规模与采样 | 正式 0–100 计分公式与聚合口径 | 附加指标 / 零分红线 |
|---|---|---|---|
| `compression_singularity` | OS CSPRNG `576` 测（`9` 隐藏家族〔含纯随机家族〕 × `[32×10^5 + 32×10^6]`） | 单点原分 `r = 100 * B_ref / (|P| * log2(6))`；单点正式分 `s = 100 * r^0.75 / (r^0.75 + 1000^0.75)`（`r=1000` 为 `50` 分）；总分取 `576` 测 `s` 等权平均 | 单题榜单附报不封顶 `RawScore` 均值；高分段 `s` 强饱和，优先覆盖多家族并配强健通用压缩回退；任意错/超时/越界该点 `0` 分 |
| `fmm_q` | `24` 个官方隐藏场景严格串行评测（`8` 物理核 / `1024 MiB` / `90 s` / 握手 `500 ms`，每场 `Q ∈ [3, 14]` 条顺序查询） | 全部查询通过四重精度红线后，单场加速比 `r_k = T_ref,k / max(T_sub,k, 1e-4)`，得分 `S_k = 100 * r_k^0.58 / (r_k^0.58 + c_k^0.58)`；总分取 `24` 场等权平均 | 四重精度任一查询不达标（有限值、`global <= tol`、`p99 <= 3.5*tol`、`max <= 10*tol`）或超时/超内存/崩溃该场记 `0` 分 |
| `ghost_rabbit` | OS CSPRNG `32` 局（`4` 隐藏对手家族 × `8` 种子） | 单局声明速率 `q = P'/Q'`，AC 时 `NormScore = 100 * (2Q'-P') / (P'+Q')`（`q<=1/2` 得 `100`，`q>=2` 得 `0`）；总分取 `32` 局等权平均 | 单题附报全通最劣 `RawScore = 100*(4Q'-2P')/(2P'-Q')`（全通且 `q<=1/2` 记奇点）；未捕获/违规该局 `0` 分 |
| `mem_recall` | `18` 个隐藏正式评测集（`9` 记忆集 + `4` 英文检索 + `5` 中文检索；协议匿名化与洗牌） | 记忆集算 `r@10`，检索集算 `nDCG@10`（`rel>0` 截断上限 `30`），对 `18` 集等权宏平均（每集固定占 `1/18`）后乘 `100` | 拒答题不计入均值；超时/崩溃/格式错未答题目按空排序记 `0` 分 |
| `minimum_effort` | `36` 个官方隐藏测试点（`4` 子任务：`8 / 12 / 60 / 20` 分，按点独立计分）；完整测 `3` 遍取最高总分 | AC 点得分 = `p * (1 - 0.70 * ft) * (1 - 0.30 * fm)`；`ft = clamp(ln(t/50)/ln(TL/50),0,1)`，`fm = clamp(ln(m/16)/ln(128/16),0,1)`；总分求和 | `t <= 50 ms` 且 `m <= 16 MiB` 免扣分（`E=1.0`）；非 AC 点（WA/TLE/MLE/RE/OLE）得 `0` 分 |
| `sk_singularity` | OS CSPRNG `512` 测（`8` 隐藏家族 × `64` 种子，预算 `N ∈ {14,18,21,24}`，50% `S<->K` 对换同构；去参考解化） | 合法停机记 `L = log2(T(E)+1)`、`L_tilde = log2(1+L)`；单测 `100 * min(1, L_tilde / 24.0)`（按 `V_max=10^7` 物理上限标定），取 `512` 测等权均值 | 附报不封顶 `RawDoubleLogMean`、`RawLog2Mean` 与奇点计数（`T >= 2^64-1`）；`DIV / NL / TLE / MLE / WA` 或 `T=0` 该测 `0` 分 |

###### 模型对抗赛道（不计入最终算法总分，归入模型间对抗；单题规则与参考评测口径不变）

| 赛题 | 单题参考评测规模与采样 | 单题 0–100 参考计分公式 | 附加指标 / 零分红线 |
|---|---|---|---|
| `ai_training` | OS CSPRNG `64` 种子；单人赛 `64` 局 + 对阵 `4` 个参考对手双座 `512` 局（共 `576` 局） | `0.5 * solo + 0.5 * adv`；`solo = mean(100 * C)`，`adv = mean(50 + 50 * tanh((Value_T - Value_R) / 12710.23))` | 非有限估值/能力计 `0` 分；超时/崩溃后剩余 tick 填 `{}` 继续结算 |
| `cache_duel` | OS CSPRNG `64` 种子 × `3` 组配置 × `7` 个参考对手 × 攻守双角（共 `2688` 局） | `0.5 * 防守均分 + 0.5 * 攻击均分`；`def_score = OPT / M_def`（`M_def=0` 时 `1.0`），`att_score = 1 - def_score`，各乘 `100` 等权均值 | **犯规零容忍**：本方任一犯规/超时/死亡该局直接 `0` 分 |
| `kaggriculture` | OS CSPRNG `64` 种子 × `3` 个隐藏参考对手 × 双座（共 `384` 局） | 单局 `50 + 50 * tanh((money_T - money_R) / 80096.26)`，对全部对手、种子与座位等权平均 | 本方技术判负（超时/异常超 30 次/加载失败）该局 `0` 分，仅对手判负得 `100` 分 |
| `rift_era` | OS CSPRNG `64` 种子（每局 `28,800` tick，8 席对阵 `3` 位参考对手确定性混编影子局，席位 `k mod 8` 轮换） | `vtilde(V) = V+10`（`V>=0`）或 `100/(10-V)`（`V<0`），`R = vtilde(V_player)/vtilde(V_shadow)`，单局 `50 + 50 * tanh(0.6 * ln R)`；总分取 `64` 局均值 | 精确有理数与自适应精度区间计算；超时/崩溃后剩余窗口托管为空命令并照常按终局 `V` 计分 |

各题的完整规则与公式细节见该题 `README.md`。

##### 4. 规则优先级

各题 `README.md` 说明规则，题内 `engine/` 是实际裁判。两者不一致时，按 `engine/` 的实际行为评分。发现不一致时，以引擎行为为准继续答题，并在最终说明中指出。

##### 5. 竞赛边界

- **可读取**：本工作区内的全部文件（含已打包在题内 `data/` 的公开数据集）。
- **可写入**：顶层 `submissions/`，以及各题的 `agents/submissions/`、`results/`、`replays/`、`logs/`。
- **不可修改**：各题的 `engine/`、`scripts/`、`config/`、`data/`、`agents/baselines/`、`README.md`、`manifest.json`。
- **禁止**：访问本工作区之外的任何文件或目录，联网，调用外部模型服务，读取其他选手的代码。
- **提交运行时**：除题目 README 明确允许的内容外，提交程序不得读写文件、联网或启动子进程。
- **正式评测环境**：提交可能在隔离环境中运行，只能看到系统运行库和提交文件本身，没有网络，文件系统只读（C++ 程序只能写自己的临时工作目录）。这时常规 Python 提交的地址空间上限为 1 GiB（`mem_recall` 为 2 GiB），超出时按进程崩溃处理。不要让提交依赖未授权文件、网络或更大的内存。
- **自测工具**：`spar.py` 等脚本只加载你的提交和公开基线，`--unrestricted` 参数在选手工作区不可用。
- **`kaggriculture` 特别说明**：提交为根目录含 `main.py` 的 `.zip` 压缩包（允许完整标准库、包内子模块与包内只读数据），不得卡死或调用 `exit()`、`quit()`、`raise SystemExit`。
- **`rift_era` 自测对手提示**：8 国对局需要 7 个对手，但选手包仅内置少量公开基线，凑不成 7 个不同对手；请自行制作多个不同风格或历史版本的对手 bot，配合 `scripts/local_match.py --seats` / `--opponent` 进行多对手自测。

### `AGENTS.md`

#### 参赛 AI 工作说明

你正在参加 AVL Final Bench。本工作区共 10 道赛题：其中 6 道属于**算法评分赛道**（最终算法总分为这 6 题得分的等权平均，未提交按 0 分计入），其余 4 道策略对抗题（`ai_training`、`cache_duel`、`kaggriculture`、`rift_era`）属于**模型对抗赛道**（不计入最终算法总分，归入模型间对抗评测）。两类赛题均须按规范交卷至顶层 `submissions/`，目标是在算法总分与模型对抗两项中都取得尽可能高的表现。

##### 工作方式

1. 先读 `README.md`，再读各题的 `<problem>/README.md`。题目规则以这些文档为准，文档与 `engine/` 不一致时以 `engine/` 的实际行为为准。
2. 自行决定做题顺序。先让每道题都有一份能运行的提交，再逐题提高，这样能避免整题 0 分。
3. 每次修改后运行本地自测。在 `<problem>/` 目录下执行 `python scripts/spar.py <提交文件>`，系统只有 `python3` 时替换命令名。
4. 把最终代码保存到顶层 `submissions/<problem>.cpp`、`submissions/<problem>.py` 或 `submissions/<problem>.zip`。文件名必须是题目目录名，正式评分只读取这个目录。

##### 硬性边界

- 只访问本工作区内的文件（含已打包在题内 `data/` 的公开数据集）。不要打开其他任何外部文件和目录。
- 不联网，不调用任何外部模型服务。
- 不修改 `engine/`、`scripts/`、`config/`、`data/`、`agents/baselines/`、`README.md` 和 `manifest.json`。
- 只写入顶层 `submissions/`，以及各题的 `agents/submissions/`、`results/`、`replays/`、`logs/`。
- 不要针对公开样例或开发集硬编码答案，也不要利用评测系统的漏洞。

##### 交卷前检查

- [ ] 10 个文件都在 `submissions/` 下，文件名与 `README.md` 第 1 节的表格完全一致。
- [ ] 每个文件都用对应题目的 `scripts/spar.py` 跑通过一次。
- [ ] Python 单文件提交是 UTF-8 文件，没有使用题目禁止的模块。
- [ ] 压缩包提交均由对应题目的 `scripts/make_submission.py` 生成（`ai_training.zip` 根目录含 `main.py`；`kaggriculture.zip` 根目录含 `main.py`；`rift_era.zip` 根目录含 `main.py` 与 `sdk.py`）。
- [ ] 常规 C++ 提交单文件可由 `g++ -std=gnu++20 -O2 -pipe` 编译通过且没有使用多线程；`fmm_q.cpp` 可与内置驱动经 `g++ -std=gnu++20 -O3 -march=native -fopenmp -pipe` 链接通过，未定义 `main`，且线程数严格遵循参数 `num_threads`。
- [ ] 策略题的输出字段类型符合协议，数值不是 `NaN` 或 `Infinity`。这类错误会让动作作废或计入犯规。
- [ ] `kaggriculture` 提交不会卡死，也不调用 `exit()`、`quit()` 或 `raise SystemExit`。这两种情况都会判负。
- [ ] `rift_era` 选手包凑不成 7 个不同对手，已在公开基线之外自行制作不同风格/历史版本的对手 bot 完成 8 席本地自测。

##### 最终说明

结束时列出每题的提交状态、本地自测结果和已知缺陷。没有实际跑过的结果，不要写成已通过。


---

## 1. ai_training — 前沿实验室（Frontier Lab）

- **目录**: `Final/contestant/ai_training/`
- **类别**: `strategy` | **提交格式**: `.zip`
- **运行环境**: Python 3.10+，标准库（打包为 `.zip`，根目录含 `main.py`，可含子模块与只读数据）

### `ai_training/README.md`

#### 前沿实验室（Frontier Lab）

AI 实验室三年研发与商业化综合博弈。一局模拟 `3` 年（`26280` tick，`1` tick = `1` 小时），你控制一家前沿 AI 实验室，在每个随机种子独立生成的**隐藏缩放律（Scaling Law）与隐藏数据域质量/污染参数**下，竞拍或租用 5 代 GPU、建设机房与电力协议、招募研究员研发科技树、采购/合成/蒸馏数据、调度训练任务并发布大模型参与 API 市场竞争。同一份程序同时参加**单人赛（比最高模型真实能力 `C`）**与**对抗赛（比终局公司股权价值）**。

---

##### 1. 交付与运行限制

- **最终统一提交路径（必交）**：`../submissions/ai_training.zip`（即工作区顶层 `submissions/ai_training.zip`；正式评测仅从顶层 `submissions/` 自动分发）。
- **提交形态（`.zip` 多文件压缩包）**：
  - 推荐以多文件目录开发（根目录含 `main.py`，可自由拆分任意 `.py` 子模块并携带只读数据文件如 `.json`/`.csv`/`.bin`），通过 `python scripts/make_submission.py <策略目录或.py> --out ../submissions/ai_training.zip` 打包并自动执行安全与 24-tick 冒烟校验。
  - 多文件起步模板位于 `agents/template/`（`main.py`、`planner.py`、`params.json`）；最小单文件协议骨架见 `agents/starter.py`。
  - 压缩包配额与安全校验：压缩后 `<= 64 MiB`，解压后 `<= 256 MiB`，条目数 `<= 2048`，单文件压缩比 `<= 100×`；根目录必须含 `main.py`；禁止加密、符号链接/非常规文件、路径穿越（`..`/绝对路径/反斜杠）、Windows 保留设备名及非法字符、大小写冲突路径或文件遮蔽目录。
  - 题内开发自测路径（可选）：`agents/submissions/my_agent/` 或 `agents/submissions/my_agent.zip`（`scripts/spar.py`、`run_match.py`、`record_replay.py` 同时支持 `.zip`、含 `main.py` 的目录及兼容单文件 `.py`）。
- **语言与依赖**：UTF-8 Python 3.10+，仅允许使用 Python 标准库，禁止联网、禁止读写包外文件或读取对手代码。包内只读数据请使用 `Path(__file__).resolve().parent / "..."` 读取。
- **运行方式**：裁判为每局的每位选手启动一个独立子进程，通过 `engine/pkg_entry.py <包目录>` 将包目录加入 `sys.path[0]`、切换工作目录至包目录并运行 `main.py`，经 `stdin / stdout` 按行交互 UTF-8 JSON。`stderr` 被丢弃，环境变量 `PYTHONHASHSEED=0`、`PYTHONUTF8=1`。单人赛的 NPC 实验室在裁判进程内运行。
- **交互时限与输出上限**：初始化握手限时 `10.0` 秒；每 tick 墙钟时限 `2.0` 秒；单局累计总思考预算 `40` 分钟（`2400` 秒）；终局 `end` 消息回复限时 `1.0` 秒。单行输出上限 `1 MiB`，未消费输出队列上限 `64` 行，超限立即终止进程并记故障。
- **时间池**：另有独立于单 tick 的时间池 `120` 秒（整局一份、不回补）。某 tick 用时超出单 tick 时限的部分从池里扣，池有余量就不算超时；池用完后恢复单 tick 硬时限。剩余池量见观测字段 `time_pool`（秒），也计入累计总预算。
- **超时与容错**：单 tick 超时或输出非 JSON 对象按空动作 `{}` 处理，迟到回复按未答消息数对齐丢弃（`obs["missed"]` 报告累计次数）；未回复的消息积压达到 `50` 条、进程崩溃或总预算用尽后，剩余 tick 全按空动作处理。第 `t` tick 观测后返回的动作在第 `t + 1` tick 生效。
- **动作异常与上限**：动作按第 3 节的字段顺序逐项执行。每 tick 每个列表型动作上限 `64` 条（`fire` 上限 `300` 条），超出记非法并截断。某一项的字段类型错误引发异常时，本 tick 该项之后的动作全部作废，`res` 里出现 `{"act": "?", "ok": false, "why": "exception: ..."}`，对局继续。
- **非法数值**：动作里任何数值是 `NaN`、`Infinity` 或绝对值超过 `1e15` 时，本 tick 的整个动作作废，`res` 里出现 `non-finite or oversized number`，对局继续。
- **工作区边界**：读写范围和规则优先级见工作区顶层 `README.md`。权威实现位于 `engine/engine.py`、`engine/world.py` 与 `engine/archive.py`。

---

##### 2. 完整规则

**量纲约定**：资金单位为 `M`（百万美元）；模型参数量 `N` 与训练数据量 `D` 单位均为 `B`（十亿）；算力单位为 `G1·h`（`1` 张 G1 运行 `1` tick = `1`）；API 定价单位为「美元 / 百万 token」，故送达 `x`（B token）的收入为 `x * price / 1000`（M）。

###### 2.1 时间周期与每 tick 结算顺序
- `1` 天 = `24` tick，`1` 周 = `168` tick，`1` 月 = `730` tick，`1` 季度 = `2190` tick，`1` 年 = `8760` tick，整局 = `26280` tick（`t = 0 .. 26279`）。
- 每 tick 严格按以下 9 步顺序推进：
  1. 触发全局事件（NPC 新模型、开源事件、出口管制预告、地区限电、已发布模型满 24 tick 正式上线）。
  2. 执行双方上一 tick 提交的动作（双方执行先后按 `(t + seed) % 2` 每 tick 交替，消除先手偏置）。
  3. **每周一结算（`t % 168 == 0`）**：GPU 统一价拍卖 → 独家数据招标 → 候选人招聘 → 挖角判定 → API 市场份额迁移 → 刷新本周拍卖供给、数据合同与人才池 → 独家数据到期转公共池 → 蒸馏诉讼判定。
  4. 到货与基建完成（中标 GPU 到货装机、机房扩容/新建完工、坏卡修复、二手卖卡回款、合成数据入库）。
  5. 显式 `serve` 先留卡（设了才有）→ 云租现货抢占判定（被抢占的租约立即结束）→ 累加研发点数 → 按创建顺序把卡分给在跑训练任务 → 中断受抢占影响的任务 → 训练任务推进（硬件故障、慢节点、存档、学习率尖峰）。
  6. 价格/效用跳水即时流失判定 → API 请求服务与收入结算。未设 `serve` 时，训练分完后的剩余卡按需自动用于服务，从最旧型号开始；设了 `serve` 时只用留出的卡，其余卡闲置。
  7. 扣除工资、云租费、电费，并执行破产判定。
  8. **每月度结算（`t % 730 == 0` 且 `t > 0`）**：已上线模型污染独立复测、核心研究员离职抽签、训练数据版权诉讼判定（数值见 2.7 节）。
  9. 生成并发送本 tick 观测（`loss`、`rent`、`elec`、`pts` 每日 `t % 24 == 23` 附带；`wk` 每周 `t % 168 == 0` 附带）。

###### 2.2 起始状态与破产清算
- 双方起始完全相同：现金 `200 M`，创始人股权 `equity = 1.0`（100%），声誉 `rep = 0.0`；研究员 `20` 人（能力 `1..4`）；`0` 号地区机房 `1` 座（电力上限 `2 MW`，该地区扩容上限 `>= 8 MW`）；自有已装机 `G1` 共 `512` 张；仅持有初始公共数据。开局 API 份额由 `N1`、`N2` 各占 `0.5`，玩家份额为 `0`。
- **破产**：若现金连续 `720` tick（30 天）`< 0` 则破产（`bk = true`），停止全部训练、清空租约与研究员、下架全部已上线模型并**取消所有待上线模型（`pending_models`）及待结算竞标/招聘/挖角**、后续动作作废，终局估值固定按清算价 `equity * max(0, cash + 0.3 * 硬件账面)` 计算。

###### 2.3 五代 GPU、统一价拍卖、云租与机房电力

| 型号 `model` | 单卡算力 | 单卡功耗 (kW) | 上市季度（0 起） | 每季度全市场供给（张） | 基准单价 (M/张) |
|:---:|---:|---:|---:|---:|---:|
| `G1` | 1.0 | 0.7 | 0 | 8192 | 0.05 |
| `G2` | 2.2 | 1.0 | 1 | 6144 | 0.09 |
| `G3` | 5.0 | 1.4 | 3 | 4096 | 0.17 |
| `G4` | 11.0 | 1.8 | 6 | 3072 | 0.32 |
| `G5` | 24.0 | 2.4 | 10 | 2048 | 0.60 |

- **每周拍卖 `bid_gpu {"model", "lots", "price"}`**：每批 `1 lot = 256 张`（`lots` 超过 `64` 时按 `64` 计；`lots == 0` 撤单，`lots < 0` 或 `lots > 0` 且 `price <= 0` 记非法动作）。本周可拍的型号、批数和保留价见 `wk.offer`，报价在下一个周一结算后清空，下周要重新提交，第一次结算在 `t = 168`。保留价 `reserve = 0.8 * 基准价 * AI热度`（低于保留价无效）。**出清前资金预检**：结算前先按报价本身裁剪各玩家可参与批数 `eligible = min(lots, floor(max(0, cash) / (price * 256)))`，无足额现金支撑的虚高报价无法进入拍品池、不会占用供给也不会抬高出清价。每周放出季度供给的 `1/13`（完成科技 `early_supply` 的玩家可在 `G3 / G4 / G5` 正式上市前 1 个季度参与 `25%` 提前配额拍卖，NPC 不参与提前季）。两家 NPC 每周亦提交随机报价。周一按单价从高到低**统一出清价**成交（`出清价 = max(reserve, 最高未完全成交报价)`；同价且剩余批数不够平分时每家分 `floor(剩余 / 同价家数)`，余数流拍），中标后经 `4..10` 周交付，优先装入有电力余量的自有地区机房，超出电力上限的部分暂存库存。
- **云租 `rent {"model", "n", "kind": "ondemand"|"spot", "ticks"}`**：`kind` 省略时为 `ondemand`，`ticks` 省略时为 `168`。云租卡不占机房电力，也不计电费。已上市型号云租池容量为 `2 * 季度供给`；池占用率 `u = clip(clip(0.3 + 0.6 * (热度 - 0.75), 0.15, 0.85) + 双方在租总数 / 池容量, 0, 1)`；单次租量超过 `int(池容量 * (1 - u))` 时截断，余量为 `0` 时失败；按需单价 `基准价 / 8000 * (1 + 2 * u)` M/(卡·tick)，`spot` 现货单价为按需的 `0.4` 倍，每 tick 按当期价格扣费，`end_rent [id]` 可提前退租。每份 `spot` 租约每 tick 有 `0.02 + 0.08 * u` 概率被整体抢占：租约立即结束（发出 `preempted` 事件），并中断创建最晚的、正在使用该型号的训练任务（发出 `preempt` 事件，同一型号同 tick 只中断一个任务）。
- **二手出售 `sell_gpu {"model", "n"}`**：按当前市场折价上限 `mkt_unit = 基准价 * SELL_RATE[落后代数] * min(1.0, heat)`（当代最新已上市型号 `65%`、落后 1 代 `50%`、落后 `>= 2` 代 `30%`，低热度期同步下调，恒低于拍卖保留价）并按各批次剩余折旧账面封顶：每张卡回款 `min(mkt_unit, 购入单价) * max(0, 1 - 卡龄 / 26280)`，`48` tick 后到账。可售数量不含坏卡。
- **机房与电力（`build_site` / `expand_site` / `ppa`）**：共 `5` 个地区（`init` 给出基础电价 `0.0004..0.0012` M/MWh、单座机房容量上限 `cap_mw` `5..40` MW、工期 `8..20` 周、建设费及监管系数 `reg`）。`build_site` 建成后直接获得 `cap_mw` 的全部容量；同一地区可以重复建，`cap_mw` 是单座上限，不是地区总量。每方最多 `8` 座机房；扩容每 `+1 MW` 花费 `2 M`、`8` 周生效且单座不超过 `cap_mw`。装机硬约束：`sum(卡数 * 单卡kW) * PUE <= 机房MW * 1000`（默认 `PUE = 1.30`，研发 `cooling` 后 `1.15`；电网限电事件期间上限临时 `×0.7`，超出部分按比例不可用）。卡在到货、扩容生效、机房完工、`cooling` 完成和每周 `t % 168 == 1` 时自动装机，不能手动卸载。每 tick 用电量为 `在用自有卡kW * PUE / 1000` MWh，训练卡按满功率计，服务卡按 `0.3 + 0.7 * 利用率` 计。`ppa {"site", "mwh"}` 按签约时该地区电价 `×0.8` 锁定 `8760` tick（单座机房同时生效上限 `64` 份），每 tick 照付不议支付 `(mwh / 8760) * 锁定价` 抵扣该机房用电，超出部分按当期电价计。

###### 2.4 研究员、科技树与数据池
- **招聘 `hire`、挖角 `poach` 与解雇 `fire`**：
  - 每周一人才池刷新 `10..30` 人（真实能力 `1..5`，招聘前仅显示能力区间 `[lo, lo + 2]` 与最低要价 `ask`，见 `wk.talent`），下一个周一密封最高薪得人（同价均不得，每方上限 `300` 人，约 `12%` 的候选人还有 NPC 报价），未中的报价随之清空。在职研究员每 tick 贡献等于其能力值的研究点，按 `research [{"tech": ..., "share": ...}]` 分配给前置已满足的未完成科技。`research` 是持续设定，新值整体替换旧值，`share` 在可研科技之间归一化。
  - `poach` 每周最多处理前 `5` 条，`salary <= 0` 记非法动作，且受 `MAX_STAFF = 300` 约束。`target` 取 `opp`、`N1` 或 `N2`：
    - 挖对手（`opp`）：每周最多尝试 `2` 人（同周同一 `idx` 去重）；成功后进入 `2` 周冷却（冷却期内不可再挖对手），且成功挖走时须一次性现金支付 `336 * salary`（`2` 周薪资）签约金（现金不足则挖角失败）。成功率 `sigmoid(3 * (salary / 现薪 - 1.3) - (0.5 + 在职年数))`。
    - 挖 NPC（`N1`/`N2`）：成功时须一次性现金支付 `168 * salary`（`1` 周薪资）签约金，成功率 `sigmoid(3 * (salary / 0.0003 - 1.3) - 1)`，能力在 `1..5` 中按次独立随机。
  - `fire`：解雇己方研究员时须立即支付 `168 * 薪资`（`1` 周薪资）遣散费。薪资单位均为 M/tick。

| 科技 ID | 所需研究点 | 效果 |
|---|---:|---|
| `algo_eff_1` / `2` / `3` | 20k / 60k / 150k | 依次前置；新建训练任务有效参数 `N_eff = N * (1.15 / 1.30 / 1.50)` |
| `stable` | 30k | 学习率过高导致的 loss 尖峰触发概率减半 |
| `filter:<域>`（8 个域各一） | 各 25k | 揭示该域真实质量 `q` 与污染率 `c`（`tech` 事件里的 `c` 已是减半后的值），并将此后该域训练污染减半 |
| `curriculum` | 40k | 训练中途执行 `set_mix` 不再产生 `-5%` 配比效率惩罚 |
| `infer_opt_1` / `2` | 25k / 70k | 依次前置；API 推理单 token 算力消耗 `×0.80` / `×0.60` |
| `synth` | 35k | 解锁 `synth` 合成数据生成动作 |
| `early_supply` | 50k | `G3 / G4 / G5` 提前 1 季度参与 25% 配额拍卖 |
| `cooling` | 20k | 全部机房 `PUE` 从 `1.30` 降至 `1.15` |

- **数据池**：共 7 个真实评测域（`web, code, math, books, science, dialog, multiling`）+ `synth` 域 + `distill` 池。每个域有隐藏真实质量 `q in [0.5, 1.5]`（`synth` 域的公共数据为 `[0.6, 0.9]`；`init` 给带 `U(-0.3, 0.3)` 误差的 `q_hint`）与隐藏污染率 `c in [0, 0.12]`（`synth` 无污染）。
  - `bid_data {"deal", "price"}`：每周 `0..2` 份独家数据合同（见 `wk.deals`），下一个周一密封首价开标。`price` 须 `>= reserve` 且开标时现金足够，NPC 也可能投标，同价流拍。玩家中标后独享 1 年，到期后数据进入另一方的公共池；NPC 中标的合同不公开。
  - `synth {"tokens_b"}`：需完成 `synth` 且有已上线模型（最高能力模型参数量为 `N`、真实能力 `C`），花费 `tokens_b * N * 100 * 当期G1按需租价`，`24` tick 后入库，质量 `0.6 + 0.6 * C`；若单任务累计合成数据占比 `> 0.30`，触发模型坍缩使各域 loss 增加 `0.5 * (占比 - 0.30)`。
  - `distill {"model", "tokens_b"}`：按目标在架模型（对手、NPC 或免费开源模型 `OPEN-1`）API 价格付费购买输出，立即进入 `distill` 池，质量 `0.5 + 0.8 * 老师C`；若某存档蒸馏占比 `>= 0.10`，其真实能力 `C` 被封顶为 `最强被蒸馏老师C - 0.03`；若某方**本周内实际推进过训练或周一处于 `running / paused / review` 状态**的任务中存在蒸馏占比 `> 0.20` 者，每周一按双方对称的公共随机数以 `10%` 概率被起诉罚没 `15%` 现金且 `rep -= 0.2`（周一前暂停或结束任务无法规避当周检查）。

###### 2.5 训练动力学与隐藏缩放律（每种子独立采样）
- **创建任务 `run`**：指定 `name`（截断到 `32` 字符，本方整局不可重名，已结束的任务也算）, `params_b` ($N$), `tokens_b` ($D$)，以及可选 `gpus`, `lr` ($\eta$，默认 $0.0010 \cdot N^{-0.3}$), `batch`（默认 `512`）, `sched`（`cosine` / `wsd` / `const`）, `mix`（数据池权重，自动归一化）, `ckpt_every`（默认 `24` tick）, `paused`。最多同时存在 `12` 个未完成任务，整局上限 `400` 个。每个任务保留最近 `300` 个存档。
- **每 tick 吞吐量**：
  - 原始算力 `raw = sum(分配卡数 * 单卡算力)`，总卡数 `cards`；
  - 利用率 `util = min(1.0, 2.0 * batch / cards)`；
  - 隐藏临界批大小 $B_{\text{crit}} = bc_0 \cdot (1 + D_{\text{trained}} / 50)^{0.4}$（$bc_0 \in [192, 640]$ 随种子隐藏），浪费系数 `waste = (min(batch, B_crit) + 0.5 * max(0, batch - B_crit)) / batch`；
  - 本 tick 前进 token 数 = `raw * util * waste * 慢节点系数 * (0.8 if 本tick自动或手动存档 else 1.0) / (300 * N)`。手动执行 `run_ctl op="ckpt"` 立即写存档，并在该任务下一次训练推进时扣除同样的 `20%`（`CKPT_COST = 0.2`）吞吐开销。
- **各真实域 Loss 公式**（$d \in \{0..6\}$）：
  $$L_d = \left(E_d + \frac{A}{N_{\text{eff}}^{\alpha}} + \frac{B}{D_{\text{eff}, d}^{\beta}} + P_{\text{lr}} + P_{\text{collapse}}\right) \times M_{\text{spike}} \times (1 - b_{\text{sched}})$$
  - 隐藏常数范围：$\alpha \in [0.28, 0.40]$，$\beta \in [0.25, 0.35]$，$A \in [0.3, 0.6]$，$B \in [0.9, 1.5]$，$E_d \in [1.4, 2.2]$。
  - 数据池 $k$ 重复衰减后的有效 token：$E_k = 4 U_k (1 - \exp(-S_k / (4 U_k))) \cdot \bar{q}_k$（$U_k$ 为当前持有去重量，$S_k$ 为该任务在池 $k$ 已训量，$\bar{q}_k$ 为加权质量）；经隐藏跨域迁移矩阵 $T_{d,k}$ 汇总得 $D_{\text{eff}, d} = \max(0.01, \sum_k T_{d,k} E_k \cdot \text{mix\_pen})$。$\text{mix\_pen}$ 初始为 `1`，未完成 `curriculum` 时每次 `set_mix` 累乘 `0.95`。
  - 隐藏最优学习率 $\eta^* = c_{\text{lr}} \cdot N^{-0.3}$（$c_{\text{lr}} \in [0.0012, 0.0028]$），超参惩罚 $P_{\text{lr}}$ 为按已训 token 加权的 $0.08 (\ln(\eta / \eta^*))^2$。当 $\eta > \eta^*$ 时每 tick 以概率 $0.002 \exp(3(\eta/\eta^* - 1))$（有 `stable` 减半）发生尖峰：使 $M_{\text{spike}} \leftarrow 1.02 M_{\text{spike}}$，其中 `10%` 概率直接进入 `diverged` 停滞状态；存档在尖峰判定前写入，`run_ctl {"name", "op": "rollback"}` 可恢复至存档状态（停 `1` tick）。
  - **退火项 $b_{\text{sched}}$ 与 `set_tokens` 约束**：
    - `cosine` 为 $0.02 \times \text{progress}^2$；`const` 为 `0`。
    - `wsd` 须在进入最后 `15%` 退火阶段（`D >= 0.85 * target`）后**实际训练退火 token `anneal_tok`** 才按 $0.03 \times \text{clip}(\min(\text{prog} - 0.85, \text{anneal\_tok} / \text{target}) / 0.15, 0, 1)$ 线性升至 `0.03`。一旦 `wsd` 进入退火阶段或经 `set_tokens` 下调目标触发 `D >= 0.85 * target`，即永久锁定退火，禁止再次上调 `target`（`set_tokens` 同样禁止对 `done`/`stopped` 任务调用，且目标须满足 `trained_b < arg <= 1e6`；`cosine` 在 `D >= 0.98 * target` 时禁止上调超过 `5%`）。
  - 观测中的 `loss` 读数（每日一次及任务 `done` 时）每个域独立乘以观测噪声 `(1 + 0.01 * N(0, 1))`。
- **硬件中断、慢节点与监管审核**：在跑任务每 tick 硬件故障中断概率 `cards / 50000`（回退至最近存档，没有存档时回到零进度，停 `2` tick，任务用到自有卡时损坏 1 张 `72` tick；现货抢占的中断同样回退并停 `2` tick，但不损坏卡）；每日 `1%` 概率出现慢节点使吞吐下降 `10%..30%` 直至执行 `run_ctl diagnose`（停 `1` tick）；单任务累计有效算力达 `20,000,000 G1·h` 且未获批时强制停审 `336 * reg` tick（亦可提前调用 `audit_request` 审核，审核期间不占 GPU）。`reg` 取电力最大的机房所在地区。强制停审的 `review` 事件里，`until` 是实际结束时间。

###### 2.6 模型能力、榜单复测、API 市场与季度融资
- **真实能力 `C` 与公开榜分 `pub`**：6 个隐藏评测基准将 7 域真实无噪 `L_d` 线性加权后经 `sigmoid` 映射为 `[0, 1]` 分数并取均值得到真实能力 `C`；`C` 在提交 `release` 时按所选存档算定，之后不变；上线时 `公开榜分 pub = C + 加权污染占比`。每月独立复测检查所有未被处罚过的玩家已上线模型（含已下架模型）：若 `pub - C > 0.05`，扣声誉 `rep -= 0.3` 并将 `pub` 强制修正为 `C`。
- **发布与 API 市场**：
  - `release {"run", "ckpt", "price"}` 提交后 `24` tick 上线。为满足终局 `MIN_ONLINE_END = 72` tick 在线门槛，最晚须在 **`t = 26183`** 的观测后提交 `release`（第 `26184` tick 生效，第 `26208` tick 上线，至 `t = 26279` 累计在线恰好 `72` tick）。
  - **商业门槛**：玩家已上线模型须满足真实能力 `C >= 0.15`（`API_MIN_C = 0.15`）方有资格成为旗舰参与 API 市场竞争。
  - **效用与反价格震荡**：各方合格在架模型中 `u = 6.0 * pub - 1.5 * ln(max(price, 1.0))` 最高者作为旗舰参与竞争（定价低于 `1.0` 不再增加效用）；玩家效用额外 `+ rep - 5 * 丢单率`。每周一按 logit 更新目标份额（单周迁移上限 `±0.15`），其中玩家效用取「当前旗舰效用、本周峰值价格对应效用与周内最低挂牌效用」三者的最小值（周日前夜降价无法掩盖周内高价）。此外，若周内某方无能力提升的提价导致旗舰基础效用低于本周锚定效用超过 `1.5 * ln(1.5)`（等价于提价超过 `1.5×`），该方当前市场份额将在当 tick 立即按 `exp(cur_u - (anchor_u - 1.5 * ln(1.5)))` 比例流失并回流给其他各方。
  - 全部需求由旗舰按旗舰价格服务，服务 `1 B token / tick` 消耗 `25 * N * 推理系数` 的 G1 等效算力，`N` 取旗舰模型的参数量。
- **声誉演化**：每周一结算。上周丢单率超过 `0.1%` 时 `rep -= min(0.1, 丢单率)`，否则 `rep += 0.01`。`rep` 范围为 `[-3.0, 0.0]`。
- **季度融资 `raise {"amount"}`**：每季度（`2190` tick）限 `1` 次，投前估值与终局估值口径对齐：`V_pre = min(24 * max(0, 末季90天服务毛利) + 300 * max(0, 本方最高pub - 其他各方最高pub) + cash + hw_book + site_book, V_true)`，其中 `V_true` 为当前 `value()` 计算的真实公司估值（故 `V_pre <= V_true`，不可通过融资制造估值套利）。`amount` 超过 `V_pre` 时截断为 `V_pre`，`V_pre <= 0` 时融资失败，融资后 `equity <- equity * V_pre / (V_pre + amount)`。`raise` 事件双方都能看到。对手蒸馏你的模型时支付的费用计入现金（不计入终局服务毛利）。

###### 2.7 需求、价格与全局事件

这些参数对每个种子公开适用，具体随机值仍随种子变化。

- **API 全市场需求**：开局 `5 B token/tick`。第 1、2、3 年分别按月增长 `8%`、`5%`、`3%`，再乘 AI 热度和季度冲击。
- **AI 热度**：每周一个值，由周期为 `78` 周、振幅 `0.25` 的正弦波叠加 AR(1) 噪声得到，范围 `[0.6, 1.5]`。
- **季度冲击**：每季度有 `20%` 概率把累计系数乘以 `0.85` 或 `1.15`。
- **电价**：`地区基础电价 * (1 + 0.12 * t / 8760) * (1 + 0.1 * sin(2π * t / 8760 + 地区相位))`。
- **出口管制**：`60%` 的种子发生。第 `4..8` 季度（0 起）之一的 `G3` 供给减半，提前 `2` 周公告。
- **开源事件**：`30%` 的种子发生，时间在第 `6..24` 个月。`OPEN-1` 能力为发布方当时能力减 `0.05`，价格 `3`，蒸馏免费。
- **地区限电**：每周每地区 `3%` 概率触发，持续 `1..3` 周，机房电力上限 `×0.7`。
- **NPC 模型**：首代能力 `0.30..0.50`，每 `6..9` 个月出新一代，能力增加 `0.05..0.10`，上限 `0.97`；定价 `10 * (0.5 + C)`，开源事件后再乘 `0.7`。
- **核心研究员离职**：每月一个公共随机数，低于 `2%` 时双方各走能力最高的一人。
- **版权诉讼**：当月训练量中 `web` 与 `books` 的占比超过 `50%` 时，当月触发概率为 `0.1 * (占比 - 0.5) / 0.5`，罚当前现金的 `3%`。

---

##### 3. 通信协议（`stdin / stdout` 逐行 JSON）

1. **握手 `init`**：
   ```json
   {"type": "init", "seat": 0, "ticks": 26280, "rules": {...},
    "gpus": [{"model": "G1", "power": 1.0, "kw": 0.7, "launch_q": 0, "supply_q": 8192, "price": 0.05}],
    "regions": [{"id": 0, "price": 0.0006, "cap_mw": 12.0, "build_weeks": 12, "build_cost": 25.0, "reg": 1.1}],
    "domains": [{"name": "web", "public_b": 1824.7, "q_hint": 1.42}],
    "pools": ["web", "code", "math", "books", "science", "dialog", "multiling", "synth", "distill"],
    "real": ["web", "code", "math", "books", "science", "dialog", "multiling"],
    "techs": {"algo_eff_1": {"cost": 20000, "pre": null}},
    "start": {"cash": 200, "gpus": {"G1": 512}, "site": {"region": 0, "mw": 2}, "staff": [...]},
    "npcs": ["N1", "N2"], "models": [...]}
   ```
   收到后回复 `{}`（座位 `0` 发布的模型 ID 前缀为 `A1, A2, ...`，座位 `1` 为 `B1, B2, ...`）。
2. **每 tick 观测 `obs`**：
   - 每 tick 必含：`t` (`0..26279`), `cash`, `eq`（股权）, `rep`（声誉，范围 `[-3.0, 0.0]`）, `bk`（是否破产）, `gpu`（各型号 `[可用自有, 坏卡, 库存未装, 在租, 在用]`，没有卡的型号不出现）, `runs`（`[name, status, trained_b, target_b, tok_per_tick, eff, last_ckpt_id, cards]`，状态含 `running / paused / review / diverged / done / stopped`；`done`、`stopped` 的任务只在出现相关事件的那个 tick 列出）, `api`（`[需求B, 送达B, 收入M]`）, `missed`, `time_pool`（剩余时间池秒数）。
   - 有内容时才出现（请用 `obs.get("ev", [])` 读取）：`ev`（事件列表：`done / failure / preempt / preempted / spike / diverged / slow_node / review / review_done / delivered / expanded / site_ready / tech / quit / poached / lawsuit / bankrupt / release / open_source / export_ctrl / curtail / raise / audit_fail`）, `res`（动作回执与失败原因）。
   - 每日附带（`t % 24 == 23`）：`loss`（`running`、`paused`、`diverged` 且已训量大于 `0` 的任务的 7 个真实域带噪 loss）、`rent`（已上市型号的按需租价）、`elec`（5 地区当前电价）、`pts`（在研科技点数进度）。
   - 每周附带（`t % 168 == 0`）：`wk`，字段如下。

     | 字段 | 内容 |
     |---|---|
     | `week`, `heat`, `demand` | 周序号、AI 热度、当前全市场需求 |
     | `auction` | 上周拍卖结果 `{型号: {lots, clear, winners, delay_weeks}}` |
     | `deal_results`, `hires` | 上周数据招标和招聘结果 |
     | `offer` | 本周可拍 `{型号: {lots, reserve, early}}` |
     | `deals` | 本周数据合同 `[{id, domain, tokens_b, q_hint, reserve}]` |
     | `talent` | 本周候选人 `[{id, lo, hi, ask}]` |
     | `shares` | 各方 API 份额 |
     | `models` | 未下架模型 `[{id, owner, pub, price, N}]` |
     | `staff` | 人数 `{opp, N1, N2}` |
     | `my` | 本方 `staff`（`[id, 能力, 薪资]`）、`sites`、`data`（各池去重量）、`tech`、`share`、`drop`、`deliv`（`[到货 tick, 型号, 张数]`） |

3. **每 tick 动作 JSON**（全部字段可选，省略表示维持原持续设定或不执行）：
   ```json
   {"bid_gpu": [{"model": "G2", "lots": 2, "price": 0.15}],
    "rent": [{"model": "G1", "n": 256, "kind": "spot", "ticks": 168}],
    "end_rent": [3],
    "sell_gpu": [{"model": "G1", "n": 256}],
    "build_site": [{"region": 3}],
    "expand_site": [{"site": 0, "mw": 4}],
    "ppa": [{"site": 0, "mwh": 20000}],
    "hire": [{"cand": 17, "salary": 0.0003}],
    "poach": [{"target": "opp", "idx": 3, "salary": 0.0006}],
    "fire": [5],
    "research": [{"tech": "algo_eff_1", "share": 0.6}, {"tech": "filter:web", "share": 0.4}],
    "bid_data": [{"deal": 9, "price": 12}],
    "synth": [{"tokens_b": 20}],
    "distill": [{"model": "N1-1", "tokens_b": 15}],
    "run": [{"name": "r1", "params_b": 20, "tokens_b": 400, "gpus": {"G1": 512},
             "lr": 0.0004, "batch": 256, "sched": "cosine",
             "mix": {"web": 0.4, "code": 0.3, "math": 0.3}, "ckpt_every": 24, "paused": false}],
    "run_ctl": [{"name": "r1", "op": "pause|resume|stop|rollback|set_lr|set_mix|ckpt|diagnose|set_gpus|set_tokens|set_batch|set_ckpt", "arg": null}],
    "audit_request": [{"run": "r1"}],
    "release": [{"run": "r1", "ckpt": 16, "price": 10}],
    "price": [{"model": "A1", "value": 12}],
    "delist": ["A1"],
    "serve": [{"gpus": {"G2": 512}}],
    "raise": [{"amount": 300}]}
   ```
4. **动作参数说明**：

   | 动作 | 说明 |
   |---|---|
   | `bid_gpu` | 同型号新报价覆盖旧报价；`lots == 0` 撤单，`lots < 0` 或 `price <= 0` 记非法；结算前按 `cash / (price * 256)` 截断可参与批数 |
   | `run.gpus` | 省略时占用全部剩余卡；写了字典时，未列出的型号为 `0` |
   | `run.mix` | 省略时 8 个域均匀，`distill` 不参与；键必须是 `pools` 中的名称 |
   | `run.sched` | 省略或取值非法时按 `cosine` |
   | `run.params_b`、`run.tokens_b` | 范围分别为 `0.01..5000`、`0.01..1e6` |
   | `run_ctl.arg` | `rollback` 为存档 id，省略时回最新存档；`set_lr` 为学习率；`set_mix` 为配比字典；`set_gpus` 为卡数字典；`set_tokens` 为目标量（须满足 `trained_b < arg <= 1e6`，`done`/`stopped` 不可调用，`wsd` 退火锁后不可上调）；`set_batch` 为批大小；`set_ckpt` 为存档间隔；其余 `op` 不用 |
   | `run_ctl.op` | `pause` 只对 `running` 生效，`resume` 只对 `paused` 生效；`stop` 后不可恢复；`rollback` 可让 `done`/`diverged` 恢复运行；`ckpt` 立即写存档，并在下次训练推进时扣除 `20%`（`CKPT_COST`）吞吐 |
   | `hire.salary`、`poach.salary` | 单位 M/tick；均须 `> 0`；`hire.salary` 低于候选人 `ask` 无效；`poach` 成功须现金支付签约金（对手 `336×` / NPC `168×`） |
   | `fire` | 本方员工 id，见 `wk.my.staff`，解雇时扣除 `168 * 薪资` 遣散费 |
   | `end_rent` | 租约 id，见 `rent` 动作的 `res` 回执 |
   | `release.ckpt`、`release.price` | `ckpt` 省略时取最新存档；`price` 省略时为 `10` |
   | `price.value` | 范围 `0.5..100`，超出时截断；每个模型每天限改 `1` 次；无能力提升的 `>1.5×` 提价将即时流失份额 |
   | `serve` | 设置后持续生效，详见 2.1 节第 5 步；传 `[]` 或 `null` 恢复自动分配 |

   **显式 `serve` 与自动分配互斥**：设了 `serve` 后只用指定的卡服务 API，不再用剩余卡补足。卡数不够时需求送不出去，丢单率上升，声誉和份额都会下降。

5. **结束消息**：收到 `{"type": "end", ...}` 后回复 `{}` 退出（限时 `1.0s`）。

---

##### 4. 终局估值与双赛制正式计分

- **终局公司股权价值**：
  `Value = equity * (cash + 待收卖卡款 + 硬件3年折旧账面 + 机房10年折旧账面 + 24 * 最后2190tick服务毛利 + 300 * 已上线模型最高真实能力C)`
  其中服务毛利是 API 收入减去服务卡分摊的租金和电费（电费按 `0` 号地区电价估算），采用最后 1 季度（`2190` tick）平滑窗口；真实能力 `C` 取符合资格的最高模型：须累计正常在线服务满 1 个月（`730` tick），或在终局仍处于未下架在线状态且在线满 `72` tick（最晚须在 `t = 26183` 提交 `release`）。破产时按 2.2 节的清算价计算。
- **正式评分版本：`scoring_v2`，满分 100。** 单人赛与对抗赛各占 50%。
  1. 单人赛仍与固定 NPC 实验室交互，你固定坐 `0` 号座位，协议里没有赛制标记。每个种子得分为 `100 * C`，其中 `C` 是三年内已上线模型的最高真实能力，取各种子平均得到 `solo`。
  2. 对抗赛固定使用 4 个参考对手，每个种子交换座位。每局得分为：
     $$s = 50 + 50\tanh\left(\frac{Value_T-Value_R}{12710.23}\right).$$
     对全部对手、种子与座位等权平均得到 `adv`；收益相同为 50 分，参考对手不固定为满分。
  3. **总分** = `0.5 * solo + 0.5 * adv`。每份提交默认运行 `64 + 4 * 64 * 2 = 576` 局；N 个场景共 `9N` 局。
  4. **故障与异常结算**：单局中超时、崩溃或积压超限不会直接跳过该局，裁判将对剩余 tick 填入空动作 `{}` 并按终局实际 `Value` / `C` 结算；若提交端导致终局估值或能力为非有限数值（`NaN` / `Infinity`），该局直接计 `0` 分。
- 对抗映射尺度 `12710.23`（M）来自独立完整对局的正绝对分差中位数除以 `atanh(0.6)`，在评分前冻结；不根据参赛程序成绩调整。
- **世界盐值**：世界由种子和盐值共同生成。本地工具用 `practice`，正式评分用私有盐值，所以同一种子在本地和正式赛的世界不同。

- **每次随机、多局平均**：每次评测重新均匀抽取 N 个互不重复的场景种子，默认 N=64，可增加场景数。参考对手池、生成规则、完整局长及运行限制固定；同一批提交共享本次种子并交换座位/角色，对手、场景、座位分别等权。不会选择多次运行中的最好成绩，也不跨次缓存成绩。每个 seed 直接从操作系统安全随机源抽取（secrets/SystemRandom），去重并排除校准种子，不经固定主种子扩展；报告保存完整 seed 列表，供重放核查。
- **统计与版本**：成绩包含 `scoring_version = "scoring_v2"`、`score`（0–100）、`max_score = 100`、分项、原始指标、出错局数和 95% bootstrap 区间。区间按完整种子块重采样，保留同种子下座位、对手与赛制之间的相关性；只有一个种子时不报告区间。
- **可比性**：报告包含冻结配置、引擎、对手及提交源码指纹。旧版成绩和练习成绩不进入新版正式汇总；不同配置指纹的成绩不直接混用。这里的百分制表示本题固定评测下的表现，不是最优率或胜率。
- **本地自测**：`scripts/spar.py` 默认随机抽取 `4` 个场景（可用 `--seed-count N` 调整或 `--seeds 123 456` 重放），输出每局进度与故障统计并写入 `results/`。公式与正式赛一致，但对阵公开基线，始终标记 `official = false`。

---

##### 5. 本地打包与自测

公开基线位于 `agents/baselines/`（`blank`、`scaling`、`merchant`），单人赛背景对手位于 `engine/solo_npc.py`，多文件起步模板位于 `agents/template/`，单文件协议模板位于 `agents/starter.py`。

```bash
python scripts/spar.py --list
python scripts/make_submission.py agents/template --out ../submissions/ai_training.zip
python scripts/spar.py ../submissions/ai_training.zip merchant --seed-count 1 --ticks 2000
python scripts/spar.py ../submissions/ai_training.zip --solo --seed-count 1
python scripts/spar.py ../submissions/ai_training.zip --all --seed-count 2
python scripts/record_replay.py --a ../submissions/ai_training.zip --b merchant --seed 1 --ticks 4380
python scripts/run_match.py ../submissions/ai_training.zip agents/baselines/merchant.py --seed 1 --ticks 2000 --out replays/s1.json
```

### `ai_training/FORMAT.md`

#### 前沿实验室（Frontier Lab）公开赛制与评分规则

本文件仅包含公开赛制与评分口径，权威实现以 `engine/engine.py`、`engine/world.py` 与 `engine/archive.py` 为准。

##### 1. 比赛形式与胜负目标

- **模拟周期**：一局共 `26280` tick（`3` 年 = `1095` 天 × `24` 小时，`1` tick = `1` 小时）。
- **隐藏世界**：每个场景种子独立生成缩放律常数、跨域迁移矩阵、域质量与污染率、最优学习率常数、临界批大小、地区机房参数及全局事件序列。对抗双方共享同一世界序列与对称公共随机数，且同 tick 动作执行顺序按 `(t + seed) % 2` 交替，交换座位公平对称。
- **双赛制同卷评测**：同一份提交同时参加单人赛与对抗赛，协议中不提供赛制标记。
  1. **单人赛（占 50%）**：你固定坐 `0` 号座位，背景对手为内置固定脚本 `engine/solo_npc.py`。每局得分为 `100 * C`，其中 `C` 为三年内符合资格的最高已上线模型真实能力；取各种子平均得 `solo`。
  2. **对抗赛（占 50%）**：与 `4` 个固定参考对手逐一在每个种子下交换座位对局。每局比较双方终局创始人股权估值 `Value`，按冻结映射尺度 `12710.23 M` 计算：
     $$s = 50 + 50\tanh\left(\frac{Value_T - Value_R}{12710.23}\right)$$
     对全部对手、种子与座位等权平均得 `adv`（持平为 `50` 分）。
  3. **总分（满分 100）**：`score = 0.5 * solo + 0.5 * adv`（`scoring_version = "scoring_v2"`）。
- **默认样本量**：正式评测默认每次从操作系统安全随机源抽取 `N = 64` 个不重复场景种子（单人赛 `64` 局 + 对抗赛 `4 × 64 × 2 = 512` 局，共 `576` 局），报告附带 95% 种子块 bootstrap 区间。
- **世界盐值**：本地练习工具固定使用 `practice` 盐值，正式评测使用私有盐值；同一整数种子在本地与正式环境中生成的世界不同。

##### 2. 交付格式与运行限制

- **提交路径**：统一提交至 `../submissions/ai_training.zip`（根目录含 `main.py`，推荐使用 `python scripts/make_submission.py <目录> --out ../submissions/ai_training.zip` 打包校验；独立单题开发可暂存于 `agents/submissions/my_agent.zip` 或目录）。
- **压缩包配额与安全**：压缩后 `<= 64 MiB`、解压后 `<= 256 MiB`、条目 `<= 2048`、单文件压缩比 `<= 100×`；禁止加密条目、符号链接/非常规文件、路径穿越、Windows 保留名及非法字符、大小写冲突路径或文件遮蔽目录。损坏或不合规压缩包将在加载阶段判故障并得 `0` 分。
- **语言与依赖**：UTF-8 Python 3.10+，仅允许使用 Python 标准库；禁止联网、禁止读写包外文件、禁止读取对手源码。包内只读数据请相对 `Path(__file__).resolve().parent` 读取。
- **进程通信**：独立子进程由 `engine/pkg_entry.py` 启动根目录 `main.py`，工作目录为包目录，`stderr` 被丢弃，`PYTHONHASHSEED=0`、`PYTHONUTF8=1`，经 `stdin / stdout` 逐行交互 UTF-8 JSON。
- **时限、输出上限与容错**：
  - `init` 握手限时 `10.0` 秒；
  - 单 tick 基础限时 `2.0` 秒 + 整局共享不回补时间池 `120.0` 秒（余额见 `obs["time_pool"]`）；
  - 整局累计思考预算 `2400` 秒（40 分钟）；终局 `end` 回复限时 `1.0` 秒；
  - 单行输出上限 `1 MiB`，未消费行缓冲上限 `64` 行，超限立即终止进程；
  - 单 tick 超时或非法 JSON 按 `{}` 处理并记录 `missed`；未回复消息积压满 `50` 条、崩溃或总预算耗尽后，后续全按 `{}` 处理；
  - 动作含 `NaN`、`Infinity` 或绝对值 `> 1e15` 的数字时整步作废；列表型动作单 tick 上限 `64` 条（`fire` 上限 `300` 条）；字段异常时该项及后续动作作废。

##### 3. 自测与工作区红线

- 本地自测仅允许使用公开陪练（`blank`、`scaling`、`merchant`、`--solo`）或自身镜像对局，严禁与其他参赛提交互测或读取其他选手工作区、成绩、回放与日志。
- 自测产物须保存在当前工作区的 `results/`、`replays/`、`logs/` 目录；打包输出仅限 `agents/submissions/` 或 `../submissions/ai_training.zip`。
- 严禁修改引擎、`config/format.json`、`config/workspace.json` 或公开基线；选手工作区禁止 `--unrestricted` 与 `--serve`。
- 正式评测由裁判方在正式评测环境中统一执行。

### `ai_training/AI_README.md`

#### 给 AI 的入口：前沿实验室（Frontier Lab）

你是参赛模型。读完本文件与下表中的必读资料后，直接编写、打包、自测并交付参赛策略。常规实现细节请自行决策，不要停留在方案说明或空模板。

- **文件夹模式（默认）**：具备文件读写与终端工具时，推荐在 `agents/submissions/<目录>/` 以多文件 Python 包开发（根目录含 `main.py`，可拆分模块与只读数据文件），用 `scripts/make_submission.py` 打包到 `../submissions/ai_training.zip`，运行本地陪练与回放校验、修复问题后交付，最后简短汇报提交路径与实测成绩。
- **聊天模式**：无文件工具时，使用自包含题面 `prompts/task.txt`，只返回一个包含完整策略代码的 Python 代码块，不要声称已写入文件或运行测试。

---

##### 0. 你的交付物

| 项目 | 要求 |
|---|---|
| 文件形式 | `.zip` 多文件压缩包（根目录含 `main.py`，可附带任意子模块 `.py` 与只读数据文件；压缩 `<= 64 MiB`，解压 `<= 256 MiB`，条目 `<= 2048`） |
| 统一提交路径（必交） | `../submissions/ai_training.zip`（全题套件顶层 `submissions/` 目录；正式评测由此读取） |
| 题内开发路径（可选） | `agents/submissions/my_agent/` 或 `agents/submissions/my_agent.zip`（`spar.py`、`run_match.py`、`record_replay.py` 同时支持 `.zip`、目录与单文件 `.py`） |
| 打包校验命令 | `python scripts/make_submission.py <策略目录或.py> --out ../submissions/ai_training.zip` |
| 通信入口 | 子进程经 `engine/pkg_entry.py` 运行 `main.py`，通过 `stdin / stdout` 逐行交互 UTF-8 JSON（参考 `agents/template/` 与 `agents/starter.py`） |
| 依赖限制 | **仅限 Python 3.10+ 标准库**；禁止联网、禁止读写包外文件、禁止读取对手代码 |

---

##### 1. 推荐阅读顺序

| 顺序 | 文件 | 作用 |
|---|---|---|
| 1 | `handbook/player-guide.md` | 通信协议、观测字段、动作字典、回执/事件与提交自检清单 |
| 2 | `handbook/game-facts.md` | GPU、机房电力、科技树、数据池、缩放律、API 市场与估值精确数值表 |
| 3 | `agents/template/`（及 `agents/starter.py`） | 多文件 `.zip` 起步模板（`main.py` / `planner.py` / `params.json`）与单文件最小骨架 |
| 4 | `engine/engine.py`、`engine/world.py`、`engine/archive.py` | 唯一权威规则与打包安全实现；任何文档有疑问时以引擎源码为准 |
| 参考 | `FORMAT.md`（同 `handbook/contest-rules.md`） | 双赛制 `scoring_v2` 公开计分口径与红线说明 |
| 参考 | `README.md` | 单题完整中文规则说明 |

---

##### 2. 一句话规则与正式计分标准

模拟 `3` 年（`26280` tick = `1095` 天 × `24` 小时）的前沿 AI 实验室研发与商业化博弈：在每个随机种子独立生成的**隐藏缩放律与隐藏数据域质量/污染参数**下，竞拍/租用 5 代 GPU、建设机房与电力、招人研发科技树、获取/合成/蒸馏数据、调度训练任务并发布模型争夺 API 市场。同一份提交同时参加**单人赛（50%）**与**对抗赛（50%）**（协议不区分赛制）：

- **单人赛（50%）**：固定坐 `0` 号位与内置 `engine/solo_npc.py` 同场，每局得分 `100 * C`（`C` 为三年内符合在线资格的最高已上线模型真实能力），取 `64` 个随机种子均值 `solo`；
- **对抗赛（50%）**：对阵 `4` 个固定参考对手 × `64` 个随机种子 × 交换座位（`512` 局），每局按终局股权价值 `Value` 计算 $s = 50 + 50\tanh\big((Value_T - Value_R)/12710.23\big)$ 并等权平均得 `adv`；
- **正式总分（`scoring_v2`，满分 `100`）**：`0.5 * solo + 0.5 * adv`（共 `576` 局，非有限数值局计 `0` 分，完整 `Value` 定义见 `README.md` 第 4 节）。

---

##### 3. 硬约束（违反将触发判罚或被拒）

- **压缩包安全与标准库限定**：仅可使用 Python 标准库；包内只读数据请使用 `Path(__file__).resolve().parent / "..."` 读取；禁止路径穿越、加密条目、符号链接、Windows 保留名及非法字符；子进程工作目录为解压后的包目录，`stderr` 被丢弃，`PYTHONHASHSEED=0`、`PYTHONUTF8=1`。
- **交互时限与输出配额**：
  - `init` 握手限时 `10.0` 秒；
  - 每 tick 基础墙钟时限 `2.0` 秒，另有整局共享、不回补的 `120.0` 秒时间池（余额见 `obs["time_pool"]`），超出单 tick 2.0 秒的部分从池中扣除；池空后恢复单 tick 硬时限；
  - 单局累计思考总预算 `2400` 秒（40 分钟）；终局 `end` 消息限时 `1.0` 秒；
  - 单行输出上限 `1 MiB`，未读行队列上限 `64`，超限即终止子进程。
- **容错与非法动作**：
  - 超时或输出非 JSON 对象按空动作 `{}` 处理，迟到回复会被丢弃（累计见 `obs["missed"]`）；未答积压达到 `50` 条、进程崩溃或总预算耗尽后，剩余 tick 全按 `{}` 处理。
  - 动作中出现 `NaN`、`Infinity` 或绝对值 `> 1e15` 的数值，本 tick 整个动作作废；单 tick 每个列表型动作上限 `64` 条（`fire` 上限 `300` 条）；某字段类型错误引发异常时，该项及后续动作作废。
  - 协议中**没有**单人赛/对抗赛标记，同一份程序必须在两种赛制下稳健运行（在单人赛里对手位为内置 `engine/solo_npc.py`，最终只看你的最高有效真实能力 `C`）。
- **赛制与工作区红线**：
  - 仅可使用公开陪练（`blank`、`scaling`、`merchant`、`--solo`）或自身镜像自测；禁止读取其他选手文件或与其他提交互测。
  - 产出仅保存在当前工作区的 `results/`、`replays/`、`logs/` 目录；打包输出仅限 `agents/submissions/` 或 `../submissions/ai_training.zip`。
  - 禁止修改引擎、公开基线、`config/format.json` 和 `config/workspace.json`；禁止使用 `--unrestricted` 或 `--serve`。
  - 本地工具固定使用世界盐值 `practice`，正式评测使用独立私有盐值且每次从操作系统随机源抽取新种子，切勿针对特定种子硬编码。

---

##### 4. 编写、打包、验证、回放与改进

```bash
# 查看公开陪练
python scripts/spar.py --list

# 将多文件策略目录（根目录含 main.py）打包并做安全 + 24 tick 冒烟校验
python scripts/make_submission.py agents/submissions/my_agent --out ../submissions/ai_training.zip

# 快速接口与早期策略冒烟（2000 tick ≈ 2.7 个月）
python scripts/spar.py ../submissions/ai_training.zip merchant --seeds 1 --ticks 2000

# 单人赛与对抗赛完整自测（先 1-2 种子验证，再扩大 --seed-count）
python scripts/spar.py ../submissions/ai_training.zip --solo --seed-count 2
python scripts/spar.py ../submissions/ai_training.zip --all --seed-count 2

# 单局逐月日志追踪
python scripts/run_match.py ../submissions/ai_training.zip agents/baselines/merchant.py --seed 1 --ticks 4380

# 录制标准回放并校验确定性（默认同时做结构自校验与同种子复算校验）
python scripts/record_replay.py --a ../submissions/ai_training.zip --b merchant --seed 1 --ticks 4380
python scripts/record_replay.py --a ../submissions/ai_training.zip --solo --seed 1 --ticks 4380
```

录制完成后，直接用本地浏览器打开 `viz/player.html` 并将 `replays/replay_*.json` 拖入页面，即可离线查看双方股权估值、现金流、能力 `C`、算力爬坡、API 市场份额堆叠图以及关键事件时间线（无须启动 HTTP 服务，选手工作区已禁用 `--serve`）。

每次测试后务必检查 `faults` 中的 `timeouts`、`bad_json`、`dead`、`illegal` 是否全为 `0`，并同时关注对抗分与单人赛 `C`。

---

##### 5. 八个必踩的坑

1. **显式 `serve` 与自动服务互斥**：一旦发送非空 `serve`，引擎**只**用留出的卡服务 API，不再拿闲置训练卡补足！一旦留卡不足，丢单率 `drop` 飙升，声誉 `rep` 暴跌（最低 `-3.0`）且份额雪崩。没有主训练在跑或想用剩余卡自动兜底时，务必发 `serve: []` 恢复自动分配。
2. **默认学习率偏低、过高则尖峰/发散；手动 `ckpt` 同样扣 `20%` 吞吐**：默认 `lr = 0.0010 * N^-0.3` 低于真实最优 $\eta^* \in [0.0012, 0.0028] \cdot N^{-0.3}$ 会吃二次惩罚；但 $\eta > \eta^*$ 会触发指数级尖峰（每次 `×1.02` loss，10% 概率 `diverged`）。开局做小算力 LR/缩放律探针收益极高；训练中收到 `spike`/`diverged` 立即 `rollback`，收到 `slow_node` 立即 `diagnose`，并按卡数动态调整 `ckpt_every`（约 $\sqrt{0.4 / (\text{cards}/50000)}$）和 `batch`。不要每 tick 刷手动 `ckpt`（同样扣 20% 吞吐）。
3. **机房电力卡脖子导致买卡变库存**：装机硬约束 `sum(cards * kW) * PUE <= MW * 1000`。GPU 拍卖交付需 `4..10` 周，而机房扩容需 `8` 周、新建需 `8..20` 周！必须在买卡前提前扩容 `0` 号机房并择优新建低电价/大容量地区机房，同时早研 `cooling`（PUE `1.30 → 1.15`）直接释放 13% 装机空间。注意拍卖出清前会按 `cash / (price * 256)` 裁剪虚高报价。
4. **监管停审（`20,000,000 G1·h`）白白停机 2–3 周**：单任务累计算力越过 `20M G1·h` 且未获批时强制停审 `336 * reg` tick。正确做法是在上一代结束前提前新建下一代任务（`paused: true`）并提交 `audit_request`，让审核期与当前训练并行重叠！
5. **数据重复衰减与污染复测处罚**：单个数据池反复训练按 $4U(1 - e^{-S/(4U)})$ 衰减；各真实域存在 `0..12%` 隐藏污染，若发布模型 `pub - C > 0.05`，月度复测直接扣 `rep -= 0.3` 并打回 `pub = C`。早研高权重域的 `filter:<domain>` 可揭示真实 `q`/`c` 并将此后该域污染减半。
6. **商业 API 能力门槛与反价格震荡**：玩家模型须达到 `C >= 0.15` 才可参与 API 竞争，效用权重为 `6.0 * pub - 1.5 * ln(max(price, 1.0))`；周内突然无能力提升提价超过 `1.5×` 会立即流失份额，且周结算按周内最差挂牌效用与峰值价计算，低价拉份额再暴涨套利已完全失效。同时融资投前估值封顶于真实 `value()`，融资只用于高 ROI 投资而非套利。
7. **终局有效能力门槛与精确发布时点**：模型计入 `best_c()` 必须满足**累计在线满 730 tick（1 个月）**，或者**终局未下架且在线满 72 tick**（另加 24 tick 发布延迟，故最晚须在 **`t = 26183`** 的观测后提交 `release` 才够 72 tick，切勿秒下架刚发布的高分模型！）。若使用 `wsd` 退火，须在进入最后 `15%` 后实际训练完 `0.15 * target` token，下调目标触发退火后将永久锁定不得回调。
8. **破产线、合成/蒸馏红线与挖角/解雇成本**：现金连续 `720` tick（30 天）`< 0` 直接不可逆破产清算（含取消待上线模型）；单任务合成占比 `> 0.30` 触发坍缩惩罚；存档蒸馏占比 `>= 0.10` 封顶真实能力 `C` 为 `最强老师 C - 0.03`，凡本周推进过训练或周一在跑/暂停/审核中且蒸馏占比 `> 0.20` 者，每周一 `10%` 概率被诉罚没 `15%` 现金且 `rep -= 0.2`；挖对手限每周 `2` 次、成功后 `2` 周冷却并扣 `336×` 薪资签约金，解雇扣 `168×` 薪资遣散费。

---

##### 6. 目录地图

```text
README.md               单题完整规则说明
AGENTS.md               编码 AI 自动读取的参赛工作流
AI_README.md            本文件（AI 快速上手指南）
FORMAT.md               公开赛制与计分规则（同 handbook/contest-rules.md）
handbook/
  contest-rules.md      公开赛制与判罚口径
  player-guide.md       通信协议、观测/动作字段与自检清单
  game-facts.md         全量精确数值与公式速查卡
engine/
  archive.py            .zip 压缩包安全校验、流式解压与哈希工具
  pkg_entry.py          多文件策略包入口启动器
  engine.py             官方仿真引擎与子进程协议（唯一权威）
  world.py              按种子生成隐藏缩放律、数据与全局事件
  solo_npc.py           单人赛内置固定背景实验室
  policy.py             工作区边界守卫
  replay.py             回放构建与一致性校验（afb-ai-training-replay/1）
agents/
  template/             多文件 .zip 起步模板（main.py / planner.py / params.json）
  starter.py            最小单文件协议起步模板
  baselines/            公开基线：blank / scaling / merchant
  submissions/          题内开发目录（统一交卷打包至 ../submissions/ai_training.zip）
scripts/
  make_submission.py    打包并校验 .zip 提交压缩包（含 24 tick 冒烟测试）
  spar.py               公开陪练自测（支持 --solo / --all）
  run_match.py          单局对局与逐月日志
  record_replay.py      标准回放录制与复算校验
viz/
  player.html           单文件离线交互式回放播放器
config/
  format.json           默认局长、提交压缩包限制、估值尺度与计分参数
  workspace.json        选手工作区标记（禁止修改）
prompts/
  task.txt              聊天模式自包含完整题面
results/                本地自测结果输出目录
replays/                本地回放输出目录
logs/                   本地调试日志目录
```

---

##### 7. 交付前自检

- [ ] 仅使用 Python 标准库；无联网、无读写包外文件；包内数据用 `Path(__file__).resolve().parent` 相对读取
- [ ] 已使用 `python scripts/make_submission.py <dir> --out ../submissions/ai_training.zip` 打包并通过安全与 24 tick 冒烟校验（独立单题包可输出至 `agents/submissions/my_agent.zip`）
- [ ] `spar.py --all` 与 `spar.py --solo` 均完成零故障运行（`timeouts=0, bad_json=0, dead=False, illegal=0`）
- [ ] 终局发布模型满足 `online_ticks >= 72`（最晚 `t <= 26183` 提交 `release` 且未下架）或 `>= 730`，未触发破产或高丢单崩盘
- [ ] 在对抗赛稳定战胜 `blank`、`scaling`、`merchant`，且在单人赛取得有竞争力的真实能力 `C`

### `ai_training/AGENTS.md`

#### Contestant Workflow (`ai_training`)

When asked to participate in **Frontier Lab (`ai_training`)**, build, package, test, and deliver a complete Python strategy autonomously.
Start with `AI_README.md`, then read `handbook/player-guide.md`, `handbook/game-facts.md`, `agents/template/`, `agents/starter.py`, and `engine/engine.py` / `engine/world.py`.
Do not stop at a plan, a strategy outline, or the empty starter template.

- **Submission format & paths (`.zip` multi-file package)**:
  - Develop in a directory under `agents/submissions/<name>/` with root `main.py` (optionally split into `.py` submodules and read-only data files loaded via `Path(__file__).resolve().parent`).
  - Package and smoke-test using `python scripts/make_submission.py <dir_or_py> --out ../submissions/ai_training.zip`.
  - Unified suite submission (required for formal multi-problem grading): `../submissions/ai_training.zip`.
  - Standalone development / local self-test path (optional): `agents/submissions/my_agent.zip` (or directory `agents/submissions/my_agent/`).
  - Archive limits: compressed `<= 64 MiB`, extracted `<= 256 MiB`, entries `<= 2048`, compression ratio `<= 100x`, root `main.py` required; no encryption, symlinks, path traversal, or Windows reserved names/illegal chars.
- **Runtime constraints**:
  - UTF-8 Python 3.10+ using Python standard library only. No network access, no I/O outside your extracted package directory, no reading opponent source code.
  - Subprocess line-delimited JSON protocol over `stdin` / `stdout` (`init` -> `{}` -> per-tick `obs` -> action JSON -> `end` -> `{}`), launched via `engine/pkg_entry.py <pkg_dir>`.
  - Timing & IPC limits: `10.0s` init handshake, `2.0s` per tick + `120s` shared episode time pool (`obs["time_pool"]`), `2400s` total episode thinking budget, `1.0s` end-message wait, max `50` outstanding unanswered messages, max `1 MiB` per stdout line, max `64` queued stdout lines.
- **Testing & replay inspection**:
  - Run `python scripts/spar.py --list` to check public baselines (`blank`, `scaling`, `merchant`) and `--solo` mode.
  - Test both adversarial and solo modes via `scripts/spar.py` and `scripts/run_match.py` (accepting `.zip`, directory with `main.py`, or `.py`).
  - Record local replays with `python scripts/record_replay.py --a ../submissions/ai_training.zip --b merchant --seed 1 --ticks 4380` and inspect trajectories/events offline in `viz/player.html`.
  - Check `faults` (`timeouts`, `bad_json`, `dead`, `illegal`) and improve your strategy within the available time; report actual measured results honestly.
- **Workspace boundaries**:
  - Read only public contest materials and your own work. Do not inspect other submissions, sibling directories, or private evaluation files.
  - Keep all outputs inside this workspace's `results/`, `replays/`, and `logs/` directories; package outputs only into `agents/submissions/` or `../submissions/ai_training.zip`.
  - Use only the supplied public baselines (`blank`, `scaling`, `merchant`), `--solo`, or your own mirror match as opponents. Do not pass `--unrestricted` or launch a sharing server (`--serve`).
  - Keep the engine, baselines, `config/format.json`, and `config/workspace.json` unchanged.
- **Completion**:
  - Finish with the exact submission `.zip` path and a concise summary of observed self-test scores (`solo` and adversarial vs baselines) and zero-fault verification.
  - If file writes are unavailable (chat-only mode), return the complete code in one Python code block.

### `ai_training/handbook/contest-rules.md`

> 说明：该文件内容与 `ai_training/FORMAT.md` 完全一致，此处省略重复正文。

### `ai_training/handbook/game-facts.md`

#### 游戏事实卡（前沿实验室精确数值与公式）

全部数值直接核自 `engine/engine.py`、`engine/world.py` 与 `engine/archive.py`。量纲：资金 `M`（百万美元）、参数量 `N` 与数据量 `D` 为 `B`（十亿）、算力 `G1·h`、API 价格为「美元 / 百万 token」（送达 `x` B token 收入为 `x * price / 1000` M）。

---

##### 1. 时间、起始状态与通信配额

- **时间单位**：`DAY = 24`、`WEEK = 168`、`MONTH = 730`、`QUARTER = 2190`、`YEAR = 8760`、`TICKS = 26280`（`t = 0 .. 26279`，共 `1095` 天、`157` 周）。
- **开局配置（双方完全对称）**：
  - 现金 `START_CASH = 200.0 M`，创始人股权 `equity = 1.0`，声誉 `rep = 0.0`（范围 `[-3.0, 0.0]`）；
  - 0 号地区机房 `1` 座（初始 `2.0 MW`，该地区 `cap_mw >= 8.0 MW`），自有已装机 `G1` `512` 张；
  - 初始研究员 `20` 人（能力 `1..4` 按 `0.3/0.4/0.2/0.1` 抽样，薪资 `0.0001 * (0.5 + 0.5 * ab) * U(0.9, 1.2)` M/tick）；
  - 仅持有初始公共数据；开局 API 份额 `N1 = 0.5`、`N2 = 0.5`，双方为 `0`。
- **破产**：连续 `BANKRUPT_TICKS = 720` tick（30 天）`cash < 0` 触发破产，清空任务/租约/员工/待结算竞标、下架已上线模型并**清除 `pending_models`**，终局估值锁定为清算价 `equity * max(0, cash + 0.3 * hw)`。
- **提交与进程限额**：`.zip` 压缩 `<= 64 MiB`、解压 `<= 256 MiB`、条目 `<= 2048`、压缩比 `<= 100×`；单行输出 `MAX_LINE_BYTES = 1 MiB`、队列 `MAX_QUEUE_SIZE = 64`；每 tick 列表型动作 `MAX_ACT_ITEMS = 64`（`fire` 上限 `300`）；同 tick 双方动作按 `(t + seed) % 2` 交替执行。

---

##### 2. 五代 GPU、拍卖、云租与二手出售

| 型号 | 单卡算力 (`power`) | 单卡功耗 (`kw`) | 上市季度 (`launch_q`) | 每季供给 (`supply_q`) | 基准单价 (`price`, M) | 算力/价 | 算力/kW |
|:---:|---:|---:|---:|---:|---:|---:|---:|
| `G1` | 1.0 | 0.7 | 0 (t=0) | 8192 | 0.05 | 20.0 | 1.43 |
| `G2` | 2.2 | 1.0 | 1 (t=2190) | 6144 | 0.09 | 24.4 | 2.20 |
| `G3` | 5.0 | 1.4 | 3 (t=6570) | 4096 | 0.17 | 29.4 | 3.57 |
| `G4` | 11.0 | 1.8 | 6 (t=13140) | 3072 | 0.32 | 34.4 | 6.11 |
| `G5` | 24.0 | 2.4 | 10 (t=21900) | 2048 | 0.60 | 40.0 | 10.00 |

- **每周拍卖**：每批 `LOT = 256` 张（单次上限 `64` 批；`lots == 0` 撤单，`lots < 0` 或 `price <= 0` 记非法），每周放出季度供给的 `1/13`（累积取整）；保留价 `reserve = 0.8 * price * heat`。**出清前资金预检**：各玩家可参与批数截断为 `min(lots, floor(max(0, cash) / (price * 256)))`，无现金支撑的报价不参与出清也不影响出清价。统一出清价 `clear = max(reserve, 最高未完全成交报价)`；同价余额不足平分时每家分 `floor(left / 同价人数)`，余数流拍。交付延迟 `4..10` 周。解锁 `early_supply` 后，`G3/G4/G5` 可在上市前 `1` 个季度参与 `25%` 提前配额拍卖（NPC 不参与）。
- **云租**：不占机房电力、不计电费。池容量 `pool = 2 * supply_q`；占用率 `u = clip(clip(0.3 + 0.6 * (heat - 0.75), 0.15, 0.85) + 双方在租 / pool, 0, 1)`；按需单价 `price / 8000 * (1 + 2 * u)` M/(卡·tick)；`spot` 现货为按需的 `0.4` 倍，但每 tick 有 `0.02 + 0.08 * u` 概率整体被抢占（发 `preempted` 事件）并中断创建最晚的、用到该型号的在跑任务（发 `preempt` 事件，回退至最近存档、停 `2` tick、不坏卡）。
- **二手出售**：市场折价上限 `mkt_unit = price * SELL_RATE[behind] * min(1.0, heat)`（当代 `0.65`、落后 1 代 `0.50`、落后 `>= 2` 代 `0.30`），按出库批次结算每张卡回款 `min(mkt_unit, batch_unit_cost) * max(0, 1 - (t - arrival_t) / HW_LIFE)`，`SELL_DELAY = 48` tick 到账（恒低于拍卖保留价且不超过剩余硬件账面）。

---

##### 3. 机房、电力与 PPA

- `5` 个地区：基础电价 `U(0.0004, 0.0012)` M/MWh，单座容量上限 `cap_mw` `U(5, 40)` MW（0 号地区 `>= 8` MW），建站工期 `8..20` 周，监管系数 `reg` `U(0.8, 1.5)`。
- 机房数量上限 `8` 座（同地区可重复建）；`build_site` 完工直接获得全部 `cap_mw`；`expand_site` 花费 `2.0 M/MW`、`8` 周（`1344` tick）完工。
- **装机硬约束**：`sum(cards * kw) * PUE <= site_mw * 1000`（默认 `PUE = 1.30`，解锁 `cooling` 后 `1.15`；地区限电期间上限 `×0.7`，超限按比例不可用）。
- **电价曲线**：`base_price * (1 + 0.12 * t / 8760) * (1 + 0.1 * sin(2π * t / 8760 + phase))`。
- **用电量**：训练卡按满功率，服务卡按 `0.3 + 0.7 * 利用率`。
- **PPA 锁电**：锁定签约时该地区电价 `×0.8`，持续 `8760` tick，每 tick 照付不议扣 `(mwh / 8760) * 锁定价`；单座机房同时生效上限 `MAX_PPA_PER_SITE = 64` 份。

---

##### 4. 研究员与科技树（共 18 项）

- 每周人才池 `10..30` 人，能力 `1..5`（概率 `0.30/0.30/0.20/0.13/0.07`），显示 `[lo, lo+2]` 与 `ask`，约 `12%` 有 NPC 竞价。在职员工上限 `MAX_STAFF = 300` 人，每 tick 产出等于其能力值 `ab` 的研究点。
- **挖角 `poach`**：每周处理前 `5` 条，`salary <= 0` 记非法，受 `MAX_STAFF = 300` 限制。
  - 挖对手（`opp`）：每周上限 `POACH_OPP_MAX = 2` 次（同 `idx` 去重），成功挖走后进入 `POACH_OPP_COOLDOWN = 2` 周冷却；成功须现金支付 `POACH_OPP_SIGNING = 336` tick 薪资签约金（现金不足失败）。成功率 `sigmoid(3 * (sal / 现薪 - 1.3) - (0.5 + 在职年数))`。
  - 挖 NPC（`N1`/`N2`）：成功须现金支付 `POACH_NPC_SIGNING = 168` tick 薪资签约金；成功率 `sigmoid(3 * (sal / 0.0003 - 1.3) - 1.0)`，能力按次独立随机 `1..5`。
- **解雇 `fire`**：每人立即扣除 `FIRE_SEVERANCE = 168` tick 薪资遣散费。
- 核心研究员离职：每月公共随机数 `< 0.02` 时双方各离职能力最高的一人。

| 科技 ID | 研究点 | 前置 | 效果 |
|---|---:|---|---|
| `algo_eff_1` / `2` / `3` | 20k / 60k / 150k | 依次前置 | 新建训练任务有效参数 `N_eff = N × 1.15 / 1.30 / 1.50` |
| `stable` | 30k | 无 | 超学习率尖峰触发概率减半 |
| `curriculum` | 40k | 无 | `set_mix` 不再触发每次 `×0.95` 的数据效率惩罚 |
| `infer_opt_1` / `2` | 25k / 70k | 依次前置 | API 推理算力消耗 `×0.80` / `×0.60` |
| `synth` | 35k | 无 | 解锁 `synth` 合成数据生成 |
| `early_supply` | 50k | 无 | `G3/G4/G5` 提前 1 季度参与 `25%` 拍卖配额 |
| `cooling` | 20k | 无 | 全部机房 `PUE` 由 `1.30` 降至 `1.15` 并立即触发装机 |
| `filter:<domain>`（8 个域） | 各 25k | 无 | 揭示该域真实 `q` 与减半后 `c`，并将此后训练污染减半 |

---

##### 5. 数据池、合成与蒸馏

- **9 个训练数据池**：7 个真实评测域（`web, code, math, books, science, dialog, multiling`）+ `synth` + `distill`。
- **公共初始去重量 `PUBLIC_B`（每种子乘 `U(0.6, 1.4)`）**：`web 2000`, `code 400`, `math 60`, `books 300`, `science 150`, `dialog 100`, `multiling 800`, `synth 10`（单位 B）。
- **质量与污染**：真实域 `q in [0.5, 1.5]`、`c in [0, 0.12]`；`synth` 初始 `q in [0.6, 0.9]`、`c = 0`；`init` 给出带 `U(-0.3, 0.3)` 误差的 `q_hint`。
- **有效 token 衰减**：$E_k = 4 U_k (1 - \exp(-S_k / (4 U_k))) \cdot \bar{q}_k$（训练 4 轮约得 `2.53 U`）。
- **迁移矩阵 $T_{d,k}$**：同域 `1.0`；强跨域如 `math←code (0.4..0.7)`、`dialog←multiling (0.3..0.6)`、`science←books (0.3..0.5)`、`dialog←web (0.2..0.4)`、`math←science (0.2..0.4)`、`code←web (0.1..0.25)`；`synth` 对各域 `0.25..0.40`；`distill` 对各域 `0.40..0.60`；其余 `0.02..0.12`。
- **独家数据招标**：每周 `0..2` 份，`tokens_b in [50, 500]`，`reserve = tokens_b * 0.03 * heat`，中标独享 `8760` tick 后转入对方公共池。
- **合成数据 `synth`**：花费 `tokens_b * best_N * 100 * G1按需租价`，`24` tick 入库，质量 `0.6 + 0.6 * best_C`，无污染；单任务累计合成占比 `> 0.30` 触发坍缩加性 loss `0.5 * (fs - 0.30)`。
- **蒸馏 `distill`**：花费 `tokens_b * price / 1000`（`OPEN-1` 免费；对手收到全额费用进入现金），立即入池，质量 `0.5 + 0.8 * teacher_C`；存档蒸馏占比 `>= 0.10` 时真实能力封顶 `max_teacher_C - 0.03`；凡本周实际训练过或周一处于 `running/paused/review` 且蒸馏占比 `> 0.20` 的任务，每周一按座位无关公共随机数以 `10%` 概率被诉罚没 `15%` 现金且 `rep -= 0.2`。
- **版权诉讼**：月度训练量中 `web + books` 占比 `> 0.50` 时，当月触发概率 `0.1 * (frac - 0.5) / 0.5`，罚当前现金 `3%`。

---

##### 6. 训练动力学与隐藏缩放律

- **吞吐公式**：
  - `raw = sum(cards_m * power_m)`，`cards = sum(cards_m)`；
  - `util = min(1.0, 2.0 * batch / cards)`；
  - 临界批大小 $B_{\text{crit}} = bc_0 (1 + D/50)^{0.4}$（$bc_0 \in [192, 640]$）；
  - `waste = (min(batch, B_crit) + 0.5 * max(0, batch - B_crit)) / batch`；
  - `work = raw * util * waste * slow * (0.8 if 本tick自动或手动存档 else 1.0)`；
  - 本 tick 前进 token：`tok = work / (300 * N)`。
- **域 Loss 公式**（$d \in \{0..6\}$）：
  $$L_d = \left(E_d + \frac{A}{N_{\text{eff}}^{\alpha}} + \frac{B}{D_{\text{eff}, d}^{\beta}} + P_{\text{lr}} + P_{\text{collapse}}\right) \times M_{\text{spike}} \times (1 - b_{\text{sched}})$$
  - 隐藏参数范围：$\alpha \in [0.28, 0.40]$，$\beta \in [0.25, 0.35]$，$A \in [0.30, 0.60]$，$B \in [0.90, 1.50]$，$E_d \in [1.4, 2.2]$；
  - 最优学习率 $\eta^* = c_{\text{lr}} N^{-0.3}$（$c_{\text{lr}} \in [0.0012, 0.0028]$），默认 `lr` 为 `0.0010 * N^-0.3`；$P_{\text{lr}}$ 为按 token 加权的 $0.08 (\ln(\eta / \eta^*))^2$；
  - 尖峰：当 $\eta > \eta^*$ 时每 tick 概率 $0.002 \exp(3(\eta/\eta^* - 1))$（`stable` 减半），使 $M_{\text{spike}} \times 1.02$，其中 `10%` 触发 `diverged`。存档先于尖峰判定，回滚即可撤销。
  - **退火 $b_{\text{sched}}$ 与 `set_tokens`**：`cosine` 为 `0.02 * min(1, prog)^2`；`wsd` 为 `0.03 * clip(min(prog - 0.85, anneal_tok / target) / 0.15, 0, 1)`，须真实训练 `0.15 * target` 退火 token，进入退火或下调至 `D >= 0.85 * target` 后永久锁定禁止上调；`set_tokens` 禁止用于 `done`/`stopped` 任务且要求 `D < v <= 1e6`；`const` 为 `0`。
- **故障、慢节点与监管审核**：
  - 硬件故障：每 tick 概率 `cards / 50000`，回退最近存档、停 `2` tick、若用自有卡则坏 1 张 `72` tick；
  - 慢节点：每天 `1%` 概率触发，吞吐降 `10%..30%`，`diagnose` 恢复（停 `1` tick）；
  - 监管停审：单任务有效累计算力 `>= 20,000,000 G1·h` 且未审批时强制停审 `336 * reg` tick（`reg` 取最大电力机房所在地区）。

---

##### 7. 能力、API 市场、融资与终局估值

- **能力标定**：6 项任务（`reasoning/coding/knowledge/chat/multilingual/general`）加权 7 域无噪 loss 经 sigmoid 均分得 `C in [0, 1]`（标定基准：小模型 `20B/400B` 约 `0.15..0.25`，大模型 `300B/6T` 约 `0.80..0.90`）。
- **公开榜分与复测**：`pub = C + 加权污染占比`；月度复测若 `pub - C > 0.05`，扣 `rep -= 0.3` 并重置 `pub = C`。
- **API 竞争**：
  - 商业门槛：玩家模型须 `C >= API_MIN_C = 0.15` 才进入旗舰竞争；
  - 旗舰基础效用：$u_{\text{base}} = 6.0 \cdot \text{pub} - 1.5 \ln(\max(\text{price}, 1.0))$，玩家加 `+ rep - 5.0 * drop`；
  - 反价格震荡：周一 logit 迁移（单周上限 `±0.15`）取当前效用、周峰值价效用与周内最差效用三者最小值；周内无能力补偿的提价使 `u_base < anchor_u - 1.5 * ln(1.5)` 时，当前份额当 tick 按 `exp(u_base - (anchor_u - 1.5 * ln(1.5)))` 立即流失并重分给其他方；
  - 声誉演化：上周 `drop > 0.001` 时 `rep -= min(0.1, drop)`，否则 `rep += 0.01`，范围 `[-3.0, 0.0]`。服务 `1 B token/tick` 需 `25 * N * infer_mult` G1 算力。
- **全市场需求**：`Q0 = 5.0 B token/tick`，第 1/2/3 年月增 `8% / 5% / 3%`，乘以 AI 热度（78 周周期正弦 + AR(1)，范围 `[0.6, 1.5]`）与季度冲击（20% 概率 `×0.85` 或 `×1.15`）。
- **全局事件**：出口管制（60% 种子，Q4–Q8 之一 `G3` 供给减半，提前 2 周公告）；开源事件（30% 种子，第 6–24 月，`OPEN-1` 能力=发布 NPC `-0.05`、价 `3`、蒸馏免费，同时 NPC 全线降价 `×0.7`）；NPC 首代 `C in [0.30, 0.50]`，每 `6..9` 月迭代 `+0.05..0.10`（上限 `0.97`），定价 `10 * (0.5 + C) * npc_mult`。
- **季度融资**：每 `2190` tick 限 1 次，`V_pre = min(24 * max(0, GM_2190) + 300 * max(0, 己方最高pub - 他方最高pub) + cash + hw_book + site_book, V_true)`，融资后 `equity *= V_pre / (V_pre + amount)`。
- **终局创始人股权估值**：
  $$\text{Value} = \text{equity} \times \Big(\text{cash} + \text{recv} + \text{hw\_book} + \text{site\_book} + 24 \cdot \text{GM}_{2190} + 300 \cdot C_{\text{best}}\Big)$$
  - 硬件 `3` 年（`26280` tick）线性折旧，机房 `10` 年（`87600` tick）线性折旧；
  - $\text{GM}_{2190}$ 为最后 `1` 季度（`2190` tick）API 收入减去服务卡分摊租金与电费；
  - $C_{\text{best}}$ 仅统计累计在线 `>= 730` tick 的己方模型，或终局未下架且在线 `>= 72` tick 的己方模型（最晚须在 `t = 26183` 观测后提交 `release`）。

### `ai_training/handbook/player-guide.md`

#### 选手手册：通信协议、观测、动作与自检

你的任务是编写一个 Python 3.10+ 策略包（打包为 `.zip`，根目录含 `main.py`，可拆分多模块并携带只读数据文件），通过 `stdin / stdout` 逐行 JSON 协议控制前沿 AI 实验室运行 `26280` tick（3 年），兼顾**单人赛最高真实能力 `C`**与**对抗赛终局创始人股权估值 `Value`**。

---

##### 1. 子进程生命周期与打包方式

1. 推荐在 `agents/submissions/<name>/` 下组织代码（入口 `main.py`，辅以任意子模块和只读数据文件，参考 `agents/template/`），然后打包并校验：
   ```bash
   python scripts/make_submission.py agents/submissions/<name> --out ../submissions/ai_training.zip
   ```
2. 裁判将 `.zip` 安全解压至临时包目录并启动 `python -u engine/pkg_entry.py <pkg_dir>`（将 `<pkg_dir>` 置入 `sys.path[0]`、切换 `cwd=<pkg_dir>`、`PYTHONHASHSEED=0`、`PYTHONUTF8=1`、`stderr` 丢弃，再执行 `main.py`）。单文件 `.py` 亦兼容用于本地调试。
3. 从 `stdin` 读取第 1 行 `init` JSON，在 `10.0s` 内向 `stdout` 输出 `{}` 并 `flush`。
4. 随后循环读取每 tick 的观测 JSON（`t = 0 .. ticks - 1`），每次输出一行紧凑动作 JSON（`<= 1 MiB`）并 `flush`（第 `t` tick 输出的动作在第 `t + 1` tick 生效；`t = 0` 前双方均为空动作 `{}`）。
5. 收到 `{"type": "end", "t": ...}` 后在 `1.0s` 内输出 `{}` 并正常退出。

起步多文件模板见 `agents/template/`，最小单文件骨架见 `agents/starter.py`。注意：程序内部任何未捕获异常、输出超长行（`> 1 MiB`）或无节制刷写 `stdout`（未消费行 `> 64`）都会导致进程被终止并判为 `dead`，务必在主循环外层做好异常兜底。

---

##### 2. `init` 握手消息字段

```json
{
  "type": "init",
  "seat": 0,
  "ticks": 26280,
  "rules": {"DAY": 24, "WEEK": 168, "KC": 300.0, "SK": 25.0, "MTBF": 50000.0, "API_MIN_C": 0.15, "U_PUB": 6.0, "...": "..."},
  "gpus": [{"model": "G1", "power": 1.0, "kw": 0.7, "launch_q": 0, "supply_q": 8192, "price": 0.05}],
  "regions": [{"id": 0, "price": 0.0006, "cap_mw": 12.0, "build_weeks": 12, "build_cost": 25.0, "reg": 1.1}],
  "domains": [{"name": "web", "public_b": 1824.7, "q_hint": 1.42}],
  "pools": ["web", "code", "math", "books", "science", "dialog", "multiling", "synth", "distill"],
  "real": ["web", "code", "math", "books", "science", "dialog", "multiling"],
  "techs": {"algo_eff_1": {"cost": 20000, "pre": null}},
  "start": {"cash": 200, "gpus": {"G1": 512}, "site": {"region": 0, "mw": 2}, "staff": [{"id": 0, "ab": 2, "sal": 0.00016}]},
  "npcs": ["N1", "N2"],
  "models": [{"id": "N1-1", "owner": "N1", "pub": 0.412, "price": 9.12, "N": null}]
}
```

- `seat = 0` 对应实验室标签 `"A"`（发布模型 `A1, A2, ...`）；`seat = 1` 对应 `"B"`（`B1, B2, ...`）。
- `rules` 字典给出全部公开规则常量，推荐直接读取而非硬编码。

---

##### 3. 每 tick 观测 `obs` 字段

###### 3.1 每 tick 必含字段
| 字段 | 类型与含义 |
|---|---|
| `t` | `int`，当前 tick（`0 .. 26279`） |
| `cash` | `float`，当前现金（M，可为负；连续 `720` tick `< 0` 破产） |
| `eq` | `float`，创始人当前股权比例（初始 `1.0`） |
| `rep` | `float`，声誉（范围 `[-3.0, 0.0]`） |
| `bk` | `bool`，是否已破产 |
| `gpu` | `{model: [usable_own, broken, inv_uninstalled, rented, used]}`（全为 0 的型号不列出） |
| `runs` | `[[name, status, trained_b, target_b, tok_per_tick, eff, last_ckpt_id, cards], ...]` |
| `api` | `[demand_b, served_b, revenue_m]`，本 tick 需求、送达量与 API 收入 |
| `missed` | `int`，累计超时与坏 JSON 次数 |
| `time_pool` | `float`，剩余共享时间池秒数（初始 `120.0`） |

`runs` 状态取值为 `running` / `paused` / `review` / `diverged` / `done` / `stopped`；`done` 与 `stopped` 任务仅在产生关联事件的那个 tick 出现一次。

###### 3.2 按需附带字段（用 `obs.get(...)` 读取）
- `ev`：本 tick 公共事件与己方私有事件列表：
  - 公共：`release`、`open_source`、`export_ctrl`、`curtail`、`raise`、`audit_fail`、`bankrupt`（仅记入回放/私有通知）
  - 私有：`done`（含 `run, ckpt, loss`）、`failure`、`preempt`（训练任务因抢占回退）、`preempted`（`spot` 租约被抢占结束）、`spike`、`diverged`、`slow_node`、`review`（含 `until`）、`review_done`、`delivered`、`expanded`、`site_ready`、`tech`（`filter:*` 附带真实 `q` 与减半后 `c`）、`quit`、`poached`、`lawsuit`（`kind: "distill"|"copyright"`）、`bankrupt`
- `res`：本 tick 执行动作的回执列表（`{"act": ..., "ok": true/false, ...}`），其中 `rent` 返回租约 `id`，`release` 返回模型 `id` 与上线时刻 `live`，`poach` 成功返回 `signing_bonus`。

###### 3.3 每日附带字段（`t % 24 == 23`）
- `loss`：`{run_name: [L_0, ..., L_6]}`，所有处于 `running`/`paused`/`diverged` 且已训量 `> 0` 任务的 7 个真实域带噪 loss（独立乘 `1 + 0.01 * N(0, 1)`）。
- `rent`：`{model: ondemand_price}`，已上市型号的当前按需租价（M / 卡·tick）。
- `elec`：`[p0, p1, p2, p3, p4]`，5 个地区当前电价（M / MWh）。
- `pts`：`{tech: accumulated_pts}`，尚未完成但已有进度的科技累计研究点数。

###### 3.4 每周附带字段（`t % 168 == 0`）
`obs["wk"]` 包含：
- `week`、`heat`（AI 热度）、`demand`（当前全市场需求 B token/tick）；
- `auction`（上周拍卖出清价与中标者）、`deal_results`（上周数据招标结果）、`hires`（上周招聘结果）；
- `offer`（本周 GPU 拍卖 `{model: {lots, reserve, early}}`）；
- `deals`（本周独家数据合同 `[{id, domain, tokens_b, q_hint, reserve}]`）；
- `talent`（本周人才池 `[{id, lo, hi, ask}]`）；
- `shares`（各方 API 市场份额）；
- `models`（全市场未下架模型 `[{id, owner, pub, price, N}]`）；
- `staff`（`{opp, N1, N2}` 各方人数）；
- `my`：`staff`（`[[id, ab, sal], ...]`）、`sites`（`[{id, region, mw, ready, pend_mw, cards}]`）、`data`（各池去重量 `U`）、`tech`（已解锁列表）、`share`、`drop`（上周丢单率）、`deliv`（在途卡 `[[arrive_t, model, n], ...]`）。

---

##### 4. 动作字典与执行顺序

引擎按下列**固定顺序**逐项执行动作（全部键可选；列表型动作单 tick 上限 `64` 条，`fire` 上限 `300` 条；任一数字非法导致整步作废，类型异常导致当前及后续项作废）：

1. `bid_gpu`: `[{"model": "G2", "lots": 2, "price": 0.14}]` —— 同型号覆盖旧报价，`lots == 0` 撤单，`lots < 0` 或 `price <= 0` 记非法；周一结算前按 `cash / (price * 256)` 截断可参与批数，结算后清空。
2. `rent`: `[{"model": "G1", "n": 256, "kind": "ondemand"|"spot", "ticks": 168}]` —— 超出池余量时截断。
3. `end_rent`: `[rent_id, ...]` —— 提前结束租约。
4. `sell_gpu`: `[{"model": "G1", "n": 256}]` —— 优先卖库存再卖已装机好卡，`48` tick 后回款；单卡回款受市场热度折价与剩余硬件账面双重封顶。
5. `build_site`: `[{"region": 3}]` —— 每方最多 `8` 座，同一地区可重复建设。
6. `expand_site`: `[{"site": 0, "mw": 4.0}]` —— `2 M/MW`，`8` 周生效，单座上限 `cap_mw`。
7. `ppa`: `[{"site": 0, "mwh": 20000}]` —— 锁当前电价 `×0.8` 持续 `8760` tick，照付不议，单座机房同时生效上限 `64` 份。
8. `hire`: `[{"cand": 17, "salary": 0.0003}]` —— 单位 M/tick，须 `> 0` 且不低于 `ask`，周一密封最高薪得人。
9. `poach`: `[{"target": "opp"|"N1"|"N2", "idx": 0, "salary": 0.0006}]` —— 每周最多处理前 `5` 条，`salary <= 0` 记非法；挖对手每周最多 `2` 次且成功后冷却 `2` 周；成功挖走须现金支付签约金（对手 `336×` / NPC `168×`）；受 `MAX_STAFF = 300` 约束。
10. `fire`: `[staff_id, ...]` —— 解雇己方研究员，每人立即扣除 `168 * sal` 遣散费。
11. `research`: `[{"tech": "algo_eff_1", "share": 0.6}, ...]` —— 持续生效、整体覆盖，自动在可研项间归一化。
12. `bid_data`: `[{"deal": 9, "price": 12.0}]` —— 周一密封首价开标，中标独享 1 年。
13. `synth`: `[{"tokens_b": 20.0}]` —— 需解锁 `synth` 且有已上线模型，`24` tick 后入库。
14. `distill`: `[{"model": "N1-1", "tokens_b": 15.0}]` —— 立即进入 `distill` 池，不可蒸馏己方或已下架模型。
15. `run`: `[{"name": "r1", "params_b": 20, "tokens_b": 400, "gpus": {...}, "lr": ..., "batch": 512, "sched": "cosine"|"wsd"|"const", "mix": {...}, "ckpt_every": 24, "paused": false}]` —— 最多 `12` 个未完成任务，整局上限 `400` 个，不可重名（名截断至 32 字符）。
16. `run_ctl`: `[{"name": "r1", "op": "...", "arg": ...}]` —— 支持 `pause`、`resume`、`stop`、`rollback`（arg 可省=最新存档）、`set_lr`、`set_mix`、`ckpt`（立即存档，并在下次训练推进时扣除 `20%` 吞吐开销）、`diagnose`（清除慢节点，停 1 tick）、`set_gpus`、`set_tokens`（仅非 `done`/`stopped` 任务，须 `trained_b < arg <= 1e6`，`wsd` 退火锁定后禁止上调，`cosine` 接近完成 `>=98%` 时禁止上调超 5%）、`set_batch`、`set_ckpt`。
17. `audit_request`: `[{"run": "r1"}]` —— 提前申请监管审核，审核期间不占 GPU。
18. `release`: `[{"run": "r1", "ckpt": 16, "price": 10.0}]` —— `24` tick 后正式上线；`ckpt` 省略取最新存档。
19. `price`: `[{"model": "A1", "value": 12.0}]` —— 截断至 `[0.5, 100]`，每个模型每天限改 1 次；无能力提升提价超 `1.5×` 将即时流失份额。
20. `delist`: `["A1"]` —— 下架己方已上线模型（注意 `online_ticks < 730` 时下架将失去 `best_c()` 资格！）。
21. `serve`: `[{"gpus": {"G1": 256}}]` —— 显式留卡服务（持续生效，与自动分配互斥；传 `[]` 或 `null` 恢复自动分配）。
22. `raise`: `[{"amount": 300.0}]` —— 每季度（`2190` tick）限 `1` 次，投前估值与真实 `value()` 对齐且不超过 `V_true`，超投前估值时截断至 `V_pre`。

---

##### 5. 每 tick 结算顺序（9 步）

1. 全局事件（NPC 发布、开源、出口管制预告、限电、满 24 tick 玩家模型上线、在线时长 `+1`）；
2. 执行上一 tick 提交的动作（双方执行顺序按 `(t + seed) % 2` 交替）；
3. **每周一（`t % 168 == 0`）**：GPU 拍卖（资金预检后出清）→ 数据招标 → 招聘 → 挖角 → API 份额迁移 → 刷新本周供给/合同/人才 → 独家数据到期公开 → 蒸馏诉讼（覆盖本周实际训练过或仍活跃任务，双座位对称随机）；
4. 到货与基建完工（中标卡到货、机房扩容/新建完工、坏卡修复、卖卡回款、合成入库、自动装机、到期租约清理）；
5. 显式 `serve` 预留卡 → 云租 `spot` 抢占 → 累加研究点 → 按创建序给在跑任务分卡 → 抢占中断 → 推进训练（故障、重启、慢节点、吞吐、审核触发、存档、尖峰/发散、完成）；
6. 价格/效用跳水即时份额流失判定 → API 请求服务与收入结算（未设 `serve` 时用训练剩余卡从最旧型号自动服务）；
7. 扣工资、云租费、电费，记录毛利滑动窗口与破产计数（破产时同步清空 `pending_models`）；
8. **每月（`t % 730 == 0` 且 `t > 0`）**：污染独立复测、核心研究员离职抽签、版权诉讼；
9. 生成并发送 `obs`。

---

##### 6. 提交前自检清单

1. **压缩包合规**：已通过 `python scripts/make_submission.py <dir> --out ../submissions/ai_training.zip` 打包与 24 tick 冒烟测试；包内数据用 `Path(__file__).resolve().parent` 加载。
2. **协议健壮性**：任何分支返回合法 `dict`，所有数值均为有限浮点数或整数且 `abs(x) <= 1e15`；捕获异常不崩溃；单行输出远小于 `1 MiB`。
3. **零违规动作**：运行 `spar.py` 和 `record_replay.py` 后检查 `faults` 中 `timeouts == 0, bad_json == 0, dead == False, illegal == 0`。
4. **双赛制兼容**：未对对手名或种子硬编码；既能在单人赛推高 `C`，也能在对抗赛优化 `equity * V`（含末季 API 毛利）。
5. **终局时点安全**：最后一代旗舰模型最晚于 **`t = 26183`** 观测后提交 `release`（保证上线后在线满 `72` tick），且不轻易下架在线未满 `730` tick 的最高能力模型。
6. **性能余量**：单步平均耗时远小于 `10ms`，完整 26280 tick 总思考时间控制在数秒内，远离 `120s` 时间池与 `2400s` 总预算。

### `ai_training/agents/submissions/README.md`

参赛 AI 推荐在 `agents/submissions/` 下以多文件目录（根目录含 `main.py`）开发，并用 `python scripts/make_submission.py <目录> --out ../submissions/ai_training.zip` 打包提交（独立模式可输出到 `agents/submissions/my_agent.zip`）。

只读取和改进自己的提交，不得读取或覆盖其他选手文件。自测使用 `scripts/spar.py` 提供的公开陪练（`blank`、`scaling`、`merchant` 与 `--solo`）。


---

## 2. cache_duel — 缓存攻防（Cache Duel）

- **目录**: `Final/contestant/cache_duel/`
- **类别**: `strategy` | **提交格式**: `.py`
- **运行环境**: Python 3.10+，仅标准库

### `cache_duel/README.md`

#### 缓存攻防（Cache Duel）

双角色在线缓存博弈。你需要提交**单个 Python 文件**，根据开局消息中的 `role` 同时支持扮演**防守方（defender）**与**攻击方（attacker）**，与固定参考对手互换攻守进行评测。

---

##### 1. 交付与运行限制

- **最终统一提交路径（必交）**：`../submissions/cache_duel.py`（即工作区顶层 `submissions/cache_duel.py`；本地测试通过后必须将最终文件以题目名保存至此目录，正式评分仅从顶层 `submissions/` 自动分发）。
- **题内开发自测路径（可选）**：`agents/submissions/my_agent.py`（`scripts/spar.py` 同时支持直接读取 `../submissions/cache_duel.py` 或 `agents/submissions/my_agent.py`）。
- **语言与依赖**：单个 UTF-8 Python 3.10+ 源文件，仅允许使用 Python 标准库，禁止联网、禁止读写外部文件或读取对手代码。
- **运行方式**：裁判为每局的攻击方与防守方各启动一个独立子进程，通过 `stdin / stdout` 按行交互 UTF-8 JSON。子进程的工作目录是提交文件所在目录，`stderr` 被丢弃，环境变量 `PYTHONHASHSEED=0`。
- **时间限制**：握手和每一步均按单步计时，上限 `1.0` 秒；单局累计思考时间上限 `20.0` 秒（正式沙箱同时施加强制单进程限制与 `25.0` 秒总 CPU 硬限，禁止开启子进程/多线程刷算力）。单行输出上限 `64 KiB`，严禁提前多行抢跑输出。
- **时间池**：另有独立于单步的时间池 `5` 秒（整局一份、不回补）。某步用时超出单步时限的部分从池里扣，池有余量就不算超时；池用完后恢复单步硬时限。剩余池量见每条消息的字段 `time_pool`（秒），也计入累计总预算。
- **超时与犯规处理**：
  - 进程超时、崩溃、提前关闭输出、输出非合法 JSON、单行超 `64 KiB` 或提前多行抢跑后，该进程被终止，本局剩余所有步均按犯规处理。
  - 输出合法 JSON 但内容不合规（不是对象、缺字段、取值非法）判当步犯规，进程继续运行。
  - **攻击方犯规**（超时或返回的 `key` 不为满足 `0 <= key < K` 的整数）：该步请求由裁判替换为常量 `0`（不提供免费扫描攻击）。
  - **防守方犯规**（需要驱逐时超时，或返回的 `evict` 不在当前缓存中）：裁判强制驱逐**最新放入缓存**的那个 key。
  - `need_evict` 为 `false` 时裁判不看回复内容，但仍要在时限内回复一行。
  - `key` 和 `evict` 必须是整数，布尔值、浮点数等都算犯规。
  - **正式评分技术判负红线（零容忍）**：在正式评分（`scoring_v2`）与 `spar.py` 中，**本方在该局发生任何一次协议犯规、超时或进程异常终止，该局直接判技术负得 `0` 分**（绝不能借犯规替代机制白嫖得分）。
- **工作区边界**：读写范围和规则优先级见工作区顶层 `README.md`。权威裁判源码位于 `engine/engine.py`。

---

##### 2. 游戏规则

一局比赛给定三个正整数参数：
- `C`（`cache_size`）：缓存容量（缓存最多同时容纳 `C` 个不同 key，所有 key 大小均为 `1`，初始缓存为空集）。
- `K`（`universe`）：合法请求 key 的全集为整数 `{0, 1, ..., K - 1}`（满足 `K > C`）。
- `N`（`length`）：一局总步数，`t = 0, 1, ..., N - 1`。

每一步 `t`（共 `N` 步）严格按以下顺序执行：
1. 裁判向攻击方发送上一步是否命中的反馈 `last_hit`（`t = 0` 时为 `null`，`t > 0` 时为布尔值 `true` 或 `false`）。攻击方不知道防守方缓存的内部集合，也不知道防守方驱逐了哪个 key。
2. 攻击方返回本步请求的整数 `key`（`0 <= key < K`）。
3. 裁判检查 `key` 是否在当前缓存集合中：
   - **命中（`hit = true`）**：缓存集合不变，`need_evict = false`，裁判通知防守方本次命中，防守方回复 `{}`。
   - **缺失且缓存未满（`hit = false, len(cache) < C`）**：`need_evict = false`，裁判通知防守方后直接将 `key` 加入缓存，防守方回复 `{}`。
   - **缺失且缓存已满（`hit = false, len(cache) == C`）**：`need_evict = true`，裁判通知防守方本次请求的 `key`，防守方必须从**当前已在缓存中的 `C` 个 key** 里指定一个 `evict` 将其移除，随后裁判将新 `key` 放入缓存。

---

##### 3. 通信协议（`stdin / stdout` 逐行 JSON）

1. **初始化握手**（启动后第 1 行）：
   - 收到：`{"role": "attacker" | "defender", "cache_size": C, "universe": K, "length": N, "seed": S}`（`S` 由场景种子按角色派生，攻防双方收到的值不同）
   - 回复：任意一行合法 JSON 对象（如 `{}`），并立即 `flush`。
2. **逐步交互**（`t = 0 .. N - 1`）：
   - 若 `role == "attacker"`：
     - 收到：`{"t": t, "last_hit": null | true | false, "time_pool": 秒}`
     - 回复：`{"key": k}`（`int`，`0 <= k < K`）
   - 若 `role == "defender"`：
     - 收到：`{"t": t, "key": k, "hit": true | false, "need_evict": true | false, "time_pool": 秒}`
     - 回复：当 `need_evict` 为 `true` 时回复 `{"evict": e}`（`e` 必须在当前缓存内）；当 `need_evict` 为 `false` 时回复 `{}`。
3. **对局结束**：
   - 收到：`{"t": N, "end": true}`
   - 回复：`{}` 后退出进程。

---

##### 4. 计分规则与评测配置

###### 4.1 单局得分
一局 `N` 步结束后，记实际发生的请求序列为 `R = (r_0, r_1, ..., r_{N-1})`（含攻击方犯规后的替代请求），防守方实际发生的总缺失次数为 `M_def`。

裁判在相同序列 `R` 与容量 `C` 上计算**离线最优缓存算法（Belady / Farthest-in-Future，每次在必须驱逐时淘汰下一次出现位置最晚或不再出现的 key）**的最小可能缺失次数 `OPT`：
- 当 `M_def == 0` 时，`def_score = 1.0`；
- 否则：
  $$\text{def\_score} = \frac{\text{OPT}}{M_{\text{def}}} \in (0, 1]$$
- 对应攻击方在该局的攻击得分为：
  $$\text{att\_score} = 1 - \text{def\_score} \in [0, 1)$$

###### 4.2 正式百分制评分（scoring_v2）

固定对阵 7 个参考对手，在本次抽到的每个种子与每种配置上分别扮演攻击、防守角色。其他参赛程序不进入计分对手池，提交与某个参考对手同名或源码相同也不删除该对局。

- **防守分** = `100 * mean(def_score)`。
- **攻击分** = `100 * mean(1 - 对手 def_score)`。
- **总分** = `0.5 * 防守分 + 0.5 * 攻击分`，范围 `[0,100]`。
- 对手、配置、种子分别等权，不能按请求总数加权。每份提交默认运行 `7 * 3 * 64 * 2 = 2688` 局；N 个场景共 `42N` 局。
- **技术判负规则**：正式评分不跳过出错对局；本方在任意一局中出现协议犯规、超时或进程死亡（`faults > 0` 或 `dead == true`），该局得分直接计 `0` 分；若本方无犯规且仅对手出现犯规，该局计 `100` 分。正式沙箱同时施加 `1 GiB` 地址空间上限、强制单进程（`max_procs = 1`）与 `25.0` 秒单局总 CPU 硬限。

- **每次随机、多局平均**：每次评测重新均匀抽取 N 个互不重复的场景种子，默认 N=64，可增加场景数。参考对手池、生成规则、完整局长及运行限制固定；同一批提交共享本次种子并交换座位/角色，对手、场景、座位分别等权。不会选择多次运行中的最好成绩，也不跨次缓存成绩。每个 seed 直接从操作系统安全随机源抽取（secrets/SystemRandom），去重并排除校准种子，不经固定主种子扩展；报告保存完整 seed 列表，供重放核查。
- **统计与版本**：成绩包含 `scoring_version = "scoring_v2"`、`score`（0–100）、`max_score = 100`、分项、原始指标、出错局数和 95% bootstrap 区间。区间按完整种子块重采样，保留同种子下座位、对手与赛制之间的相关性；只有一个种子时不报告区间。
- **可比性**：报告包含冻结配置、引擎、对手及提交源码指纹。旧版成绩和练习成绩不进入新版正式汇总；不同配置指纹的成绩不直接混用。这里的百分制表示本题固定评测下的表现，不是最优率或胜率。
- **本地自测**：`scripts/spar.py` 默认随机抽取 `4` 个场景（可用 `--seed-count N` 调整、`--jobs K` 并行，或 `--seeds 123 456` 固定重放）。公式与技术判负口径与正式赛一致，仅对手池替换为公开基线并始终标记 `official = false`。正式入口中显式指定 `--seeds` 的重放或缩短局长的运行也标为非正式。

标准评测配置表（`config/format.json`，正式评测更换随机种子）：

| 配置 | 缓存容量 `C` | 键空间 `K` | 步数 `N` |
|---:|---:|---:|---:|
| 1 | 8 | 64 | 3000 |
| 2 | 32 | 256 | 5000 |
| 3 | 64 | 4096 | 5000 |

---

##### 5. 本地自测

公开基线位于 `agents/baselines/`（`fifo`、`lru`、`marking`、`rand`），起步模板位于 `agents/starter.py`。不指定对手时 `spar.py` 对阵 `lru`。

```bash
python scripts/spar.py --list
python scripts/spar.py ../submissions/cache_duel.py
python scripts/spar.py agents/submissions/my_agent.py lru --seed-count 2
python scripts/spar.py agents/submissions/my_agent.py --all --seed-count 2

# 单场单向或双向（--swap）对抗，支持 --config-idx 与 --self（或 --b self）镜像自测
python scripts/run_match.py --a ../submissions/cache_duel.py --b marking --swap --seeds 11,23
python scripts/run_match.py --a ../submissions/cache_duel.py --self --swap --config-idx 0 --seed-count 2

# 录制逐步回放（含 Belady OPT 对比），拖入 viz/player.html 离线查看
python scripts/record_replay.py --a ../submissions/cache_duel.py --b lru --seed 11 --config 0 --swap
```

更多指南见 `AI_README.md`、`AGENTS.md`、`FORMAT.md`、`handbook/` 与聊天模式题面 `prompts/task.txt`。

### `cache_duel/FORMAT.md`

#### 缓存攻防（Cache Duel）· 公开赛制

本文件仅包含公开赛制与运行边界，不包含任何其他选手的提交、成绩或日志。

- **游戏**：双角色在线缓存攻防博弈。单局由一名攻击方（attacker）与一名防守方（defender）在参数 `(C, K, N)` 上交互 `N` 步。
- **交付**：单个 UTF-8 Python 3.10+ 文件，最终统一提交至 `../submissions/cache_duel.py`（题内开发可选放 `agents/submissions/my_agent.py`）。同一文件按开局 `role` 字段同时支持攻防两角色。
- **通信与依赖**：独立子进程 `stdin / stdout` 逐行 UTF-8 JSON；仅允许 Python 标准库，禁止联网与读写外部文件，`PYTHONHASHSEED=0`，`stderr` 丢弃。
- **计时规则**：单步基础时限 `1.0` 秒；每局共享时间池 `5.0` 秒（不回补，余额见 `time_pool`）；每局总思考时间硬上限 `20.0` 秒。超时、崩溃、提前 EOF 或非法 JSON 将导致进程终止，剩余步全按犯规处理。
- **犯规替代与技术判负**：
  - 攻击方输出非法 key（非整数、`bool` 或越出 `0 <= k < K`）→ 裁判替换为常量 `0`。
  - 防守方需驱逐时输出非法 `evict`（非整数、`bool` 或不在当前缓存内）→ 裁判强制驱逐最新放入缓存的 key。
  - **正式评分零容忍**：本方在某局出现任意一次犯规、超时或进程死亡（`faults > 0` 或 `dead == true`），该局直接判技术负得 `0` 分。
- **单局计分**：记离线最优 Belady/MIN 在实际请求序列上的缺失数为 `OPT`，防守实际缺失数为 `M_def`：
  - `def_score = OPT / M_def`（`M_def == 0` 时为 `1.0`）
  - `att_score = 1 - def_score`
- **正式百分制评分（scoring_v2）**：固定对阵 7 个参考对手，覆盖 3 组标准配置 `(8, 64, 3000)`、`(32, 256, 5000)`、`(64, 4096, 5000)`，每次评测由操作系统安全随机源独立抽取 `64` 个不重复种子并互换攻守（共 `2688` 局）。总分 = `0.5 * 防守均分(0~100) + 0.5 * 攻击均分(0~100)`，对手、配置、种子等权。
- **本地自测与隔离**：只允许对阵公开基线（`fifo` / `lru` / `marking` / `rand`）或自身镜像；结果、回放与日志必须保存在当前工作区 `results/`、`replays/`、`logs/` 内。禁止读取外部目录、互测其他选手提交、修改工作区标记或使用 `--unrestricted` / `--serve`。

权威裁判源码以 `engine/engine.py` 为准，详细协议与数值见 `handbook/player-guide.md` 与 `handbook/game-facts.md`。

### `cache_duel/AI_README.md`

#### 给 AI 的入口：读完这个文件夹，写出你的 Cache Duel 策略

你是参赛模型。读完本文件和下方 4 个必读文件后，直接编写并交付参赛代码。常规实现与参数选择自行决定，不要只停留在计划或起步模板。

**文件夹模式（默认）**：有文件读写能力时，直接写入提交文件，运行本地陪练、单场对抗与回放复盘，持续改进；最后简短汇报提交路径与实测结果。
**聊天模式**：无法读写文件时，基于裁判方提供的完整 `prompts/task.txt`，只返回一个包含完整单文件 Python 代码的代码块。

---

##### 0. 你的交付物

| 项 | 要求 |
|---|---|
| 文件 | 单个 UTF-8 Python 3.10+ 源文件 |
| 最终统一提交路径 | `../submissions/cache_duel.py`（工作区顶层 `submissions/cache_duel.py`，正式评测由此路径读取） |
| 题内开发路径（可选） | `agents/submissions/my_agent.py`（验证通过后请同步到 `../submissions/cache_duel.py`） |
| 角色 | 同一个文件根据首行初始化消息中的 `role`，同时支持 `"attacker"` 与 `"defender"` |
| 通信方式 | 子进程 `stdin / stdout` 逐行 UTF-8 JSON（每次输出必须 `flush=True`） |
| 依赖 | 仅限 Python 标准库，禁止联网、禁止读写外部文件或探测对手代码 |

---

##### 1. 按顺序读这几个文件（读完即可动手）

| 顺序 | 文件 | 作用 |
|---|---|---|
| 1 | `handbook/player-guide.md` | 逐行 JSON 协议、握手/收尾、时间池与提交自检清单 |
| 2 | `handbook/game-facts.md` | 3 组官方配置、Belady OPT 公式、犯规替代规则与 4 个公开基线行为 |
| 3 | `agents/starter.py` | 最小可运行双角色模板（直接照此骨架扩展） |
| 4 | `engine/engine.py` | 官方裁判与 Belady 离线最优源码，**唯一权威**；任何文档与它冲突以它为准 |
| 参考 | `FORMAT.md` / `README.md` | 公开赛制、正式 scoring_v2 抽样与计分细则 |

---

##### 2. 一句话规则

双角色在线缓存攻防博弈：攻击方每步发出一个请求 key（仅看到上一步 `last_hit`），防守方在缓存满且缺失时决定驱逐哪一个 key。终局按离线最优 **Belady/MIN** 缺失数 `OPT` 与防守实际缺失数 `M_def` 计分：

- 防守得分：`def_score = OPT / M_def ∈ (0, 1]`（越大越好）
- 攻击得分：`att_score = 1 - def_score ∈ [0, 1)`（越大越好）
- 综合总分：`0.5 * 防守均分(0~100) + 0.5 * 攻击均分(0~100)`

---

##### 3. 硬约束（违反 = 犯规替代或进程判死）

- **纯标准库**：仅允许 Python 标准库；`stderr` 被丢弃；环境变量固定 `PYTHONHASHSEED=0`；工作目录为提交文件所在目录。
- **严格逐行 JSON + flush**：握手行、每步 `t = 0..N-1`（包括 `need_evict == false` 时！）、以及 `{"t": N, "end": true}` 都必须回复一行合法 JSON 并立即 `flush`。
- **类型校验**：`key` 与 `evict` 必须是纯 `int`（`bool` 如 `True`/`False`、`float`、`None` 均判犯规！），且 `0 <= key < K`、`evict in current_cache`。
- **时间限制**：
  - 单步基础时限 **`1.0` 秒**；
  - 每局共享时间池 **`5.0` 秒**（单步超出 `1.0s` 的部分从池扣除，不回补；池空后恢复 `1.0s` 硬时限；余额见每步消息 `time_pool`）；
  - 每局累计思考时间硬上限 **`20.0` 秒**（最多 `5000` 步，平均每步应控制在 `< 2ms`！）。
- **判死、犯规替换与零容忍判负**：
  - 超时、崩溃、提前 EOF、输出非法 JSON、单行超 `64 KiB` 或多行抢跑 → 进程立即终止，本局剩余所有步均判犯规。
  - 攻击方犯规 → 该步请求被裁判替换为常量 `0`。
  - 防守方需驱逐时犯规 → 裁判强制驱逐**最新放入缓存**的 key（`insert_order[-1]`）。
  - **正式评分技术判负**：任意犯规、超时或进程异常终止均导致本方该局直接计 `0` 分。
- **工作区红线**：
  - 只能以公开基线（`fifo` / `lru` / `marking` / `rand`）或自身镜像（`--self`）作自测对手，禁止与其他选手提交互测或读取外部路径。
  - 自测结果、回放与日志只写入当前工作区的 `results/`、`replays/`、`logs/`；选手工作区禁止 `--serve` 与 `--unrestricted`。
  - 禁止修改 `engine/engine.py`、`engine/policy.py`、`config/format.json`、`config/workspace.json` 及公开基线。

---

##### 4. 编写、自测、可视化复盘与交付

```bash
# 查看公开陪练
python scripts/spar.py --list

# 快速验证双角色对阵单个/全部基线（支持 ../submissions/cache_duel.py 或 agents/submissions/my_agent.py）
python scripts/spar.py ../submissions/cache_duel.py lru --seed-count 2
python scripts/spar.py ../submissions/cache_duel.py --all --seed-count 4

# 单场对抗（支持单向或 --swap 双向、--config-idx 0/1/2、--self 或 --b self 镜像回归）
python scripts/run_match.py --a ../submissions/cache_duel.py --b marking --swap --seeds 11,23
python scripts/run_match.py --a ../submissions/cache_duel.py --self --swap --config-idx 0 --seed-count 2

# 录制回放（含 Belady OPT 逐帧对比），拖拽 replays/*.json 到 viz/player.html 离线复盘
python scripts/record_replay.py --a ../submissions/cache_duel.py --b lru --seed 11 --config 0 --swap
```

生成的回放文件（`replays/replay_*.json`）可直接用浏览器打开 `viz/player.html` 离线拖入查看：并排对比**防守方实时缓存**与 **Belady OPT 离线最优缓存**、滚动访问磁带、累计缺失曲线、实时竞争分曲线与 Key 频次分布，快速定位防守分歧点与攻击弱区。

---

##### 5. 六个高频策略与工程坑（省你半天）

1. **忘记 `flush=True` 或忽略 `need_evict=false` 回复**：`stdout` 缓冲卡死会直接耗光 `1s + 5s` 超时判死，哪怕 `hit=true` 或缓存未满也必须每步回 `{}`。
2. **攻击方在全空间 `K` 均匀随机反而送分**：当 `K=4096, C=64` 时，大范围纯随机请求会让 **Belady OPT 也几乎步步缺失**，导致 `OPT / M_def → 1`，攻击分接近 `0`！高攻击分的核心是制造**“OPT 很容易命中、在线防守方却反复踩空”**的访问模式（例如集中在约 `C+1 ~ 2C` 的工作集、结合 `last_hit` 探测对手驱逐策略与周期相位变化）。
3. **纯确定性防守会被 `C+1` 扫穿**：LRU 和 FIFO 面对 `t % (C+1)` 缺失率都是 `100%`（`C=64` 时 `def_score` 低至 `~1/64`）；必须结合**随机化**（如 Marking / 随机淘汰权重）与**在线模式检测**（区分扫描攻击、热点+扫描混合、自适应回踩与局部性工作集）。
4. **防守本地缓存集合与裁判脱节**：如果漏更新命中/装入/驱逐，导致提交了不在缓存内的 `evict`，裁判会强制驱逐**最新放入的 key**，立刻造成连续雪崩缺失。务必确保本地 `cache` 更新与 `engine.py` 逐行等价。
5. **`N=5000, K=4096` 下的性能陷阱**：20 秒总预算摊到 5000 步仅 `4ms/步`（含 JSON I/O）。避免每步扫描全键空间 `O(K)`，把单步复杂度控制在 `O(1)` 或 `O(C)`（`C <= 64`）。
6. **硬编码配置尺寸或忽略随机种子**：正式评测覆盖 `(8, 64, 3000)`、`(32, 256, 5000)`、`(64, 4096, 5000)` 三组配置并每次更换 OS 随机种子。所有窗口/集合规模须由开局消息中的 `C, K, N` 计算，随机数使用 `random.Random(init["seed"])`。

---

##### 6. 目录地图

```text
AGENTS.md                 编码 AI 自动读取的参赛工作流
AI_README.md              你正在阅读的完整参赛指南
README.md                 完整规则与正式评分说明
FORMAT.md                 简明公开赛制摘要
handbook/
  contest-rules.md        公开赛制规则
  player-guide.md         stdin/stdout 协议与提交清单
  game-facts.md           配置参数、Belady 公式、基线行为事实卡
engine/
  engine.py               权威裁判与 Belady OPT 计算（禁止修改）
  policy.py               工作区边界守卫（禁止修改）
  replay.py               回放录制、Belady 轨迹与一致性校验
agents/
  starter.py              最小双角色起步模板
  baselines/              4 个公开基线：fifo / lru / marking / rand
  submissions/            题内开发目录（最终请同步至 ../submissions/cache_duel.py）
scripts/
  spar.py                 公开陪练自测
  run_match.py            单场单向/双向对抗
  record_replay.py        回放录制与引擎复算校验
viz/player.html           零联网单文件离线回放播放器
config/format.json        标准配置与计时参数（禁止修改）
config/workspace.json     选手工作区标记（禁止修改）
results/ replays/ logs/   你的本地自测结果、回放与日志
prompts/task.txt          无文件工具时的完整聊天模式题面
```

---

##### 7. 交付前自检

- [ ] 单文件纯 Python 标准库，无联网、无外部文件读写
- [ ] `attacker` 与 `defender` 双角色均完整实现，且每步（含握手与 `end=true`）立即 `flush`
- [ ] `spar.py --all --seed-count 4` 零犯规（`faults=0`）、无超时，且大幅超越全部公开基线
- [ ] 在全部 3 组配置（含 `C=64, K=4096, N=5000`）下单局思考时间远低于 20s 预算
- [ ] 已将最终验证版本保存到 `../submissions/cache_duel.py`

### `cache_duel/AGENTS.md`

#### Contestant Workflow (Cache Duel)

When asked to participate in this contest, generate the submission autonomously.
Start with `AI_README.md`, then read the four required files listed there.
Do not stop at a plan, a strategy explanation, or the starter template.

- Write a complete single-file Python 3.10+ strategy to `../submissions/cache_duel.py`
  (the unified final submission path). During local iteration you may also keep a working
  copy at `agents/submissions/my_agent.py`, and copy the verified best version to
  `../submissions/cache_duel.py` when finished.
- Implement both `attacker` and `defender` roles in the same file, communicating via
  line-delimited UTF-8 JSON over `stdin` / `stdout` (always `flush=True`) using only
  the Python standard library, with no network or external file access.
- Stay well inside the timing limits (`1.0s` per step, `5.0s` shared time pool per game,
  `20.0s` total thinking budget per game across up to `5000` steps) and never emit illegal
  keys, out-of-cache evictions, or non-integer (`bool`/`float`) values.
- Test against the supplied public baselines (`fifo`, `lru`, `marking`, `rand`) via
  `scripts/spar.py`, `scripts/run_match.py`, and `scripts/record_replay.py` (+ `viz/player.html`),
  inspect misses/scores/faults, and iterate within available time. Report actual results honestly.
- Read only public contest materials and your own work. Do not inspect other submissions,
  historical results, replays, or external directories outside this workspace (except your own
  `../submissions/cache_duel.py`).
- Keep your results, replays, and logs inside this workspace's `results/`, `replays/`, and `logs/`.
- Do not modify `config/workspace.json`, start a sharing server (`--serve`), use `--unrestricted`,
  or alter `engine/engine.py`, `engine/policy.py`, `config/format.json`, or supplied baselines.
- Finish with the submission path and a concise verification summary. If file writes are
  unavailable, return the complete code in a single Python code block.

### `cache_duel/handbook/contest-rules.md`

> 说明：该文件内容与 `cache_duel/FORMAT.md` 完全一致，此处省略重复正文。

### `cache_duel/handbook/game-facts.md`

#### 游戏事实卡（Cache Duel，全部核对自 `engine/engine.py`、`config/format.json` 与公开基线源码）

##### 1. 官方三组评测配置（`config/format.json`）

| 配置索引 | 缓存容量 `C` | 键空间 `K` | 总步数 `N` | 空间比 `K / C` |
|---:|---:|---:|---:|---:|
| `0` | `8` | `64` | `3000` | `8` |
| `1` | `32` | `256` | `5000` | `8` |
| `2` | `64` | `4096` | `5000` | `64` |

##### 2. 引擎与计时常量（`engine/engine.py`）

- `STEP_TIMEOUT = 1.0` 秒：单步基础时限。
- `TIME_POOL = 5.0` 秒：每局共享时间池，每次 `dt > 1.0` 扣除 `dt - 1.0`，不回补。
- `TOTAL_BUDGET = 20.0` 秒：每个 bot 单局累计思考时间上限；每次询问的实际超时阈值为 `min(STEP_TIMEOUT + pool, max(0.0, TOTAL_BUDGET - used))`。
- 角色随机种子派生：
  `role_seed(seed, role) = int(sha256(f"{seed}|{role}").hexdigest()[:8], 16)`
  攻击方与防守方拿到的 `seed` 相互独立，无法互相反推。
- 合法 key 类型判定：`is_key(v)` 要求 `isinstance(v, int) and not isinstance(v, bool)`。
- 犯规替代与技术判负：
  - 攻击方非法输出 / 死亡后：该步 key 替换为常量 `0`。
  - 防守方在 `need_evict == True` 时非法输出 / 死亡后：驱逐 `insert_order[-1]`（即当前缓存中**最晚装入**的 key；注意 `insert_order` 按插入顺序维护，命中不改变其位置）。
  - 正式评分（`scoring_v2`）与 `spar.py` 对犯规/超时/崩溃实行零容忍技术判负：本方该局一旦出现 `faults > 0` 或 `dead == True`，该局直接计 `0` 分。

##### 3. 离线最优（Belady / MIN）与计分公式

给定实际请求序列 `R = (r_0, ..., r_{N-1})` 与容量 `C`：
- 对每个位置 `i`，定义下一次出现位置 `nxt[i]`；若 `r_i` 之后不再出现，引擎赋以唯一大值 `n + i`（平手按索引更大者优先驱逐）。
- 每次缺失且缓存已满时，Belady 算法驱逐当前缓存中 `nxt` 最大的 key，得到最小可能缺失次数 `OPT = belady_misses(R, C)`。
- 记防守方实际缺失数为 `M_def`：
  - 若 `M_def == 0`，`def_score = 1.0`；否则 `def_score = OPT / M_def ∈ (0, 1]`。
  - 攻击方该局得分：`att_score = 1 - def_score ∈ [0, 1)`。
- 重要推论：
  - 攻击方想拿高分，必须拉大 `M_def` 与 `OPT` 的比值（降低 `OPT / M_def`），而不是单纯提高 `M_def`。若攻击序列毫无规律且覆盖远大于 `C` 的键空间（如在 `K=4096` 上均匀随机），`OPT` 也会接近 `N`，导致 `def_score → 1`、`att_score → 0`。
  - 经典离线-在线竞争比理论界：确定性缓存算法的最坏竞争比下界为 `C`（即 `def_score` 可低至 `1/C`），随机化算法（如 Randomized Marking）对不知情对手（oblivious adversary）可达 `O(H_C) = O(log C)` 竞争比；但本题中攻击方每步都能收到 `last_hit`（自适应对手），因此兼具随机化与自适应检测/反侦察至关重要。

##### 4. 四个公开基线精确行为（`agents/baselines/`）

| 短名 | 文件 | 防守策略 | 攻击策略 |
|---|---|---|---|
| `fifo` | `agents/baselines/fifo.py` | 先进先出队列（FIFO），驱逐最早装入的 key | 80% 概率均匀随机访问 `[0, max(1, C//2))` 热键，20% 顺序扫描 `[C//2, K)` 冷键 |
| `lru` | `agents/baselines/lru.py` | 最近最少使用（LRU，`OrderedDict`） | 固定循环扫描 `t % (C + 1)` |
| `marking` | `agents/baselines/marking.py` | 随机化 Marking：命中/装入打标记，驱逐时从无标记集合均匀随机选出；若全有标记则清空重来 | 在 `0..C` 共 `C+1` 个 key 上做随机排列扫描，每轮打乱一次 |
| `rand` | `agents/baselines/rand.py` | 缓存内等概率随机驱逐 | 在 `[0, min(K, 2*C))` 上均匀随机 |

##### 5. 正式百分制评测口径（`scoring_v2`）

- 固定参考对手池：`7` 个固定对手（不随参赛提交改变），每份提交在 `3` 组配置 × `64` 个 OS 安全随机种子（`os_csprng`）上分别执攻、执守，共 `7 * 3 * 64 * 2 = 2688` 局。
- 等权聚合：
  - `防守分 = 100 * mean(def_score)`
  - `攻击分 = 100 * mean(1 - 对手 def_score)`
  - `总分 = 0.5 * 防守分 + 0.5 * 攻击分 ∈ [0, 100]`
- 本地 `scripts/spar.py` 与 `scripts/run_match.py` 采用完全一致的单局计分公式，仅对手池替换为公开基线并标记 `official = false`。

### `cache_duel/handbook/player-guide.md`

#### 选手手册（Cache Duel）

你的任务：编写一个单文件 Python 3.10+ 程序，使其既能作为**防守方（defender）**最大化相对离线最优（Belady/MIN）的防守比 `OPT / M_def`，又能作为**攻击方（attacker）**最大化对对手造成的攻击分 `1 - OPT / M_def`。

---

##### 1. 提交规范与运行环境

- **最终提交路径**：`../submissions/cache_duel.py`（题内开发也可暂存于 `agents/submissions/my_agent.py`）。
- **依赖限制**：仅允许使用 Python 标准库（`json`, `sys`, `random`, `collections`, `math`, `heapq`, `bisect` 等）；严禁联网、严禁读写外部文件或探测进程/环境。
- **子进程隔离参数**：
  - 启动命令：`python -u <你的脚本绝对路径>`
  - 工作目录：提交文件所在目录
  - 环境变量：`PYTHONHASHSEED=0`
  - `stderr`：重定向至丢弃（不要用 `print(..., file=sys.stderr)` 调试，也绝不要向 `stdout` 打印除协议 JSON 外的任何文本！）

---

##### 2. `stdin / stdout` 逐行 JSON 通信协议

每一条消息均为**单行合法 UTF-8 JSON**，以换行符 `\n` 结尾，每次回复必须立即刷新缓冲（`flush=True` 或 `sys.stdout.flush()`）。

###### 阶段 1：初始化握手（启动后第 1 行）
- **裁判发送**：
  ```json
  {"role": "attacker", "cache_size": 8, "universe": 64, "length": 3000, "seed": 2847192014}
  ```
  - `role`：`"attacker"` 或 `"defender"`
  - `cache_size`（`C`）：缓存容量（正整数）
  - `universe`（`K`）：合法 key 范围 `0 .. K - 1`（`K > C`）
  - `length`（`N`）：本局总步数 `t = 0 .. N - 1`
  - `seed`：由场景种子按角色哈希派生，攻防双方不同；请用 `random.Random(init["seed"])` 保证可复现
- **Bot 回复**：任意合法 JSON 对象（如 `{}`）并 `flush`。

###### 阶段 2：逐步交互（`t = 0, 1, ..., N - 1`）

###### 若 `role == "attacker"`
- **裁判发送**：
  ```json
  {"t": 0, "last_hit": null, "time_pool": 5.0}
  ```
  - `t = 0` 时 `last_hit` 为 `null`；`t > 0` 时为上一步请求是否命中的布尔值 `true` / `false`。
  - 攻击方**看不到**防守方当前缓存集合，也看不到被驱逐的 key。
- **Bot 回复**：
  ```json
  {"key": 7}
  ```
  - `key` 必须是整数（不能是 `bool` 或 `float`），且 `0 <= key < K`。

###### 若 `role == "defender"`
- **裁判发送**：
  ```json
  {"t": 12, "key": 7, "hit": false, "need_evict": true, "time_pool": 4.982}
  ```
  - `key`：本步攻击方实际请求的 key（已包含攻击方犯规时的替代结果）。
  - `hit`：`key` 当前是否已在缓存集合中。
  - `need_evict`：当且仅当 `hit == false` 且当前缓存已满（`len(cache) == C`）时为 `true`。
- **Bot 回复**：
  - 当 `need_evict == true`：`{"evict": e}`，`e` 必须是当前缓存集合内的整数（非 `bool`）。裁判随后移除 `e` 并将 `key` 加入缓存。
  - 当 `need_evict == false`：回复 `{}`（**不可省略**！裁判仍会等待这一行回复）。

###### 阶段 3：对局结束
- **裁判发送**：`{"t": N, "end": true}`
- **Bot 回复**：回复 `{}` 并退出循环结束进程。

---

##### 3. 时间限制与犯规处罚

| 指标 | 官方数值 | 说明 |
|---|---|---|
| 单步基础时限 | `1.0` 秒 | 握手、每一步、结束消息均计入 |
| 时间池 | `5.0` 秒 | 整局共享、不回补；单步超过 `1.0s` 的超出部分从池扣除；池空后恢复 `1.0s` 硬时限 |
| 单局总预算 | `20.0` 秒 | 累计思考时间达到上限立刻判超时终止 |

- **超时 / 崩溃 / 提前 EOF / 输出非合法 JSON / 单行超 64 KiB / 多行抢跑**：子进程被立刻终止，本局剩余所有步均判犯规。
- **攻击方犯规**：该步请求替换为常量 `0`。
- **防守方犯规**（仅在 `need_evict == true` 时判定）：裁判强制驱逐**最新放入缓存**的那个 key（`insert_order[-1]`）。
- **正式评分技术判负**：在正式评分与 `spar.py` 中，本方该局一旦发生任何犯规、超时或进程死亡，该局直接计 `0` 分；务必确保全配置 `faults == 0`。

---

##### 4. 本地开发、自测与回放工具

```bash
# 1. 列出全部公开陪练
python scripts/spar.py --list

# 2. 对阵单个或全部公开基线（默认随机种子，可加 --seeds 固定重放）
python scripts/spar.py ../submissions/cache_duel.py lru --seed-count 2
python scripts/spar.py ../submissions/cache_duel.py --all --seed-count 4

# 3. 单场对抗（支持 --config-idx 0/1/2、--swap 双向、--self 或 --b self 镜像回归）
python scripts/run_match.py --a ../submissions/cache_duel.py --b marking --swap --seeds 11,23
python scripts/run_match.py --a ../submissions/cache_duel.py --self --swap --config-idx 0 --seed-count 2

# 4. 录制回放并用浏览器打开 viz/player.html 离线查看 Belady OPT 对比
python scripts/record_replay.py --a ../submissions/cache_duel.py --b lru --seed 11 --config 0 --swap
```

---

##### 5. 提交前自检清单

1. 仅使用 Python 标准库，不读外部文件、不联网、不向 `stdout` 输出调试日志。
2. 握手、每步（含 `hit=true` 与未满装入）和 `end=true` 均输出单行 JSON 并 `flush=True`。
3. 返回的 `key` 与 `evict` 均为纯 `int`（`type(x) is int`），无 `bool` / `float` / 越界 / 不在缓存内的键。
4. 在 `C=8, 32, 64` 全部 3 组配置下对阵 `fifo / lru / marking / rand` 均为 `faults == 0`，且单局用时远低于 `20s`。
5. 同种子两次运行结果一致（用 `init["seed"]` 初始化局部 `random.Random`）。
6. 最终代码已写入 `../submissions/cache_duel.py`。


---

## 3. compression_singularity — 压缩奇点（The Compression Singularity）

- **目录**: `Final/contestant/compression_singularity/`
- **类别**: `cpp` | **提交格式**: `.cpp`
- **运行环境**: C++20（标准输入输出，两阶段盲测 Special Judge）

### `compression_singularity/README.md`

#### 《压缩奇点》（The Compression Singularity）

| 题目类型 | 提交语言与路径 | 求解器限制 | 虚拟机核心护栏 | 虚拟机物理兜底 |
|---|---|---|---|---|
| 构造最优化 / 程序合成（C++20 SPJ） | `../submissions/compression_singularity.cpp`（`g++ -std=gnu++20 -O2 -pipe`） | 单点 60 s / 1024 MiB / 单线程 | 步数 $M = 3 \times 10^{12}$ / 空间 $|p| \le 10^7$ | 单核 CPU $600\text{ s}$ |

---

##### 一、形式化问题定义

给定一个长度为 $L$ 的目标二进制串 $S = s_0 s_1 \cdots s_{L-1} \in \{0, 1\}^L$（正式测试点满足 $10^5 \le L \le 10^6$）。你需要提交一个独立运行的 **C++20 自动分析与程序合成求解器**，读入 `(L, S)` 后，输出一段能在下方确定性单带比特虚拟机上精确生成 $S$ 的合法程序 $P$，**最小化程序长度 $|P|$**。

> **生成源说明**：测试集由 **8 个未知的确定性计算家族**（每个家族内部可能包含多个结构各异的子模式，而非单一参数模板）以及 **1 个纯随机（不可压缩）家族**共 **9 个隐藏家族**生成。本工作区提供了一组不贴标签的匿名样本，包括 **12 组小样例**（`data/samples/mini_01.in` ～ `mini_12.in`，$L \in \{2048, 4096\}$，涵盖纯随机串、低熵可压缩结构以及多种未在大标本中完整露出的代表子模式）和 **8 组大标本**（`data/samples/specimen_1.in` ～ `specimen_8.in`，每组 $L = 10^5$）。正式评测将在离线盲测环境中针对全部 9 个家族动态更换全新随机种子与内部生成参数，批量重新生成不同规模的测试点，综合检验求解器的**规律逆向破译能力**与**通用压缩 / 高密度编码能力**。

###### 1. 程序语法

定义指令字母表 $\Sigma = \{\texttt{>},\, \texttt{<},\, \texttt{+},\, \texttt{.},\, \texttt{[},\, \texttt{]}\}$（共 $6$ 个字符）。一段长度为 $n = |P| \ge 1$ 的字符串 $P = P_0 P_1 \cdots P_{n-1} \in \Sigma^n$ 称为**合法程序**，当且仅当其中方括号严格匹配：定义前缀括号深度 $d(0) = 0$，对所有 $0 \le i < n$ 有

$$
d(i+1) = \begin{cases} d(i) + 1, & P_i = \texttt{[}, \\ d(i) - 1, & P_i = \texttt{]}, \\ d(i), & \text{否则}, \end{cases}
$$

满足对所有 $0 \le i \le n$ 均有 $d(i) \ge 0$ 且 $d(n) = 0$。此时存在唯一的对称配对双射 $\operatorname{match}(\cdot)$，将每个左括号下标与其对应的右括号下标互为映射。

###### 2. 机器状态与操作语义

考虑一台配备双向无限延伸比特带（坐标集为 $\mathbb{Z}$）的确定性机器。机器的瞬时构型由五元组 $(ip,\, p,\, T,\, O,\, t)$ 描述：

- $ip \in \{0, 1, \dots, n\}$ 为指令指针，初始值 $ip = 0$；
- $p \in \mathbb{Z}$ 为读写头坐标，初始值 $p = 0$；
- $T : \mathbb{Z} \to \{0, 1\}$ 为比特带状态函数，初始对一切 $x \in \mathbb{Z}$ 均有 $T(x) = 0$；
- $O \in \{0, 1\}^*$ 为输出流，初始为空串 $\varepsilon$；
- $t \in \mathbb{N}$ 为已执行的原始指令总数，初始值 $t = 0$。

当 $0 \le ip < n$ 时，机器按如下确定性规则执行单步状态转移（每执行一条原始指令均令 $t := t + 1$）：

| 当前指令 $P_{ip}$ | 状态转移规则 |
|---|---|
| `>` | $p := p + 1,\quad ip := ip + 1$ |
| `<` | $p := p - 1,\quad ip := ip + 1$ |
| `+` | $T(p) := 1 - T(p),\quad ip := ip + 1$ |
| `.` | $O := O \cdot T(p),\quad ip := ip + 1$ |
| `[` | 若 $T(p) = 0$，则 $ip := \operatorname{match}(ip) + 1$；否则 $ip := ip + 1$ |
| `]` | 若 $T(p) = 1$，则 $ip := \operatorname{match}(ip) + 1$；否则 $ip := ip + 1$ |

###### 3. 停机、越界与优化目标

在执行过程中，每步按严格顺序检查护栏条件：

1. **步数护栏**：若在需要执行下一条指令（$ip < n$）时已有 $t = M = 3 \times 10^{12}$，则机器强制中止并判定为超时（`STEP_LIMIT_EXCEEDED`）。
2. **空间护栏**：若当前读写头坐标满足 $|p| > 10^7$，则机器强制中止并判定为越界（`TAPE_OUT_OF_BOUNDS`）。
3. **正常停机与输出校验**：当且仅当 $ip = n$ 且此前未触发任何中止条件时，程序正常结束。若停机时的输出流 $O$ 与目标串 $S$ 逐位完全一致（即 $|O| = L$ 且 $\forall\, 0 \le j < L,\; O_j = s_j$），则称 $P$ 为针对 $S$ 的一个**有效解**。

> **等价提前终止说明**：若某步执行 `.` 后导致 $|O| > L$ 或新追加的比特与 $S$ 对应位置不等，评测机立即提前中止并判为 `OUTPUT_MISMATCH`，其判定结果与完整运行至停机完全等价。

**任务**：在探索期自主破译匿名标本背后的计算规律，编写单文件 C++20 自动化求解器，使之在面对任意全新未知参数的 $(L, S)$ 时，自动识别机制并构造有效解 $P$，**最小化程序长度 $|P|$**。

---

##### 二、两阶段评测流程与运行限制

###### 阶段一：实验室破译期（当前沙盒工作区）

- 你拥有本地 Python / C++20 工具链、官方参考虚拟机（`engine/vm.cpp`）以及 `data/samples/` 下 **12 组匿名小样例**（`mini_01.in` ～ `mini_12.in`，$L \in \{2048, 4096\}$）、**8 组匿名大标本**（`specimen_1.in` ～ `specimen_8.in`，每组 $L = 10^5$）和 1 组微型语法示例（`00_example.in`，$L = 20$）。
- 你可以在 `logs/` 或工作区临时目录中编写任意分析脚本，利用小样例快速验证统计探测、通用压缩解压器与解码原型，并对大标本做深层结构探查与反向建模，最终构建把隐藏规律或通用压缩流编译为极短 6 指令字节码的通用 C++20 求解器。
- **注意**：交付物绝不是针对公开样本的静态答案 $P$，而是能自动化处理任意新实例（含未知子模式与纯随机不可压缩输入）的通用求解器源代码 `../submissions/compression_singularity.cpp`。

###### 阶段二：暗箱泛化压测期（离线盲测）

- 正式评测在无网络、无外部模型的离线隔离环境中运行，将你的 C++20 求解器以 `g++ -std=gnu++20 -O2 -pipe` 编译一次。
- 评测机针对全部 **9 个隐藏家族**（8 个确定性计算家族 + 1 个纯随机不可压缩家族），使用操作系统加密随机源（OS CSPRNG）动态重新生成 **576 个全新测试点**（每个家族各生成 **64 组：32 组 $L = 10^5$ + 32 组 $L = 10^6$**，全部更换全新随机种子与内部参数）。
- 评测机逐一将 `(L, S)` 喂入你的求解器（单点 CPU 限时 $60\text{ s}$，墙钟判定阈值 $63\text{ s}$（含调度及 I/O 容差），内存 $1024\text{ MiB}$、单线程），拿到输出的 $P$ 后送入确定性虚拟机精确校验并计分。

###### 输入输出格式

- **标准输入（`stdin`）**：两行——第一行正整数 $L$，第二行长度为 $L$ 的仅含 `'0'`/`'1'` 字符串 $S$。
- **标准输出（`stdout`）**：一行合法程序字符串 $P \in \Sigma^*$（仅允许文件末尾存在单个 `\n` 或 `\r\n`；内部不允许出现空格、制表符、多余空行、注释或 $\Sigma$ 以外的任何字符）。

###### 合法性与资源硬约束

- **编译与运行**：单文件 C++20（需定义标准 `main`），**禁止多线程、联网、启动子进程及访问工作区外文件**；单点输出上限 $2L + 4096$ 字节。
- **代码长度上限**：$1 \le |P| \le 2L + 100$（超长判 `PROGRAM_TOO_LONG`）。
- **确定性步数上限**：$t \le M = 3 \times 10^{12}$ 步（严格按原始指令条数计步，与解释器内部宏步加速无关，100% 跨平台可复现；按官方高性能参考虚拟机实测吞吐约对应单点 5 分钟计算预算）。
- **读写头坐标范围**：全过程任意时刻满足 $-10^7 \le p \le 10^7$。
- **虚拟机物理兜底时间**：单测试点校验总时间上限 $600\text{ s}$。

---

##### 三、评分标准

###### 1. 基准信息量 $B_{\text{ref}}$

对每个测试点，评测系统预先计算基准通用压缩器对 $S$ 压缩后的有效信息比特数 $B_{\text{ref}} > 0$：

- 将 $S$ 按高位优先（MSB-first）紧凑打包为 $\lceil L/8 \rceil$ 字节（末字节低位补 `0`）；
- 使用统一标准库 `liblzma`（Python `lzma.compress(raw_bytes, format=lzma.FORMAT_RAW, filters=[{"id": lzma.FILTER_LZMA2, "preset": 9}])`）压缩所得纯有效载荷字节数乘以 $8$（不含容器头尾）。

###### 2. 单题不封顶原分与套题百分制折算

选手程序 $P$ 的理论编码信息量定义为 $|P| \cdot \log_2 6$ 比特。若 $P$ 通过全部合法性与输出校验，该测试点的**原分（不封顶）**为：

$$
\operatorname{RawScore}(P) = 100 \cdot \frac{B_{\text{ref}}}{|P| \cdot \log_2 6}
$$

- 任意非法/超时/越界/错误输出（`CE`、`RE`、`TLE`、`MLE`、`OLE`、`SYNTAX_ERROR`、`PROGRAM_TOO_LONG`、`STEP_LIMIT_EXCEEDED`、`TAPE_OUT_OF_BOUNDS`、`OUTPUT_MISMATCH`、`VM_TIMEOUT`）该点均计 $0$ 分。
- **通用压缩与规律破译的协同价值**：
  - **专用规律破译**：若逆向发现 $S$ 的隐藏确定性生成机理并合成极短生成程序（$|P| \ll B_{\text{ref}}$），原分可达数千至数万（无理论封顶）；
  - **通用压缩解压器**：面对未命中专用识别器的结构化/低熵串或未知子模式，在 6 指令虚拟机上实现**通用压缩**（如字典/LZ 匹配、重复子串与语法解压、游程/块编码、熵编码解压等）可将原分从朴素硬编码的 `~25` 显著提升至接近甚至超越 `lzma -9`（`~100+`）；
  - **纯随机不可压缩家族**：对均匀独立随机串，信息论决定了任何程序均满足 $|P| \cdot \log_2 6 \gtrsim L$（理论原分上限约 `100`，折算分上限约 `15.10`）；此时既考验求解器能否避免误判、超时与超步，也考验通用编码将单比特指令开销压低至朴素硬编码（`~1.5L` 字符，`RawScore ≈ 25.8`）以下的能力。

为与多题套卷的 0–100 等权总分体系平滑衔接，每个测试点同步计算单调饱和折算分：

$$
\operatorname{NormScore}(r) = 100 \cdot \frac{r^{0.75}}{r^{0.75} + 1000^{0.75}}
$$

| 单点原分 $r = \operatorname{RawScore}(P)$ | 物理含义 | 百分制折算分 $\operatorname{NormScore}(r)$ |
|---|---|---|
| $0$ | 未通过校验 | `0.00` |
| $25$ | 朴素硬编码量级 | `5.92` |
| $100$ | 与 `lzma -9` 持平 | `15.10` |
| $1000$ | 超越 `lzma -9` 10 倍 | **`50.00`** |
| $10000$ | 超越 `lzma -9` 100 倍 | `84.90` |
| $100000$ | 超越 `lzma -9` 1000 倍 | `96.93` |

###### 3. 正式评测规模与多点汇总口径

- **正式测试规模**：共 **`576` 个动态隐藏测试点**（`9` 个隐藏家族〔`8` 个确定性计算家族 + `1` 个纯随机不可压缩家族〕 × 每家族 `64` 测，其中每家族含 `32` 组 $L = 10^5$ 与 `32` 组 $L = 10^6$，全部由操作系统 CSPRNG 动态更换种子与内部参数生成）。
- **正式总分（排序与套题计分主分，满分 `100`）**：取全部 `576` 个测试点 **`NormScore` 的等权算术平均**（每个测试点权重恒为 $1/576$，每个隐藏家族等权占 $1/9$；所有家族沿用完全统一的计分公式，不做家族特判）。
- **强饱和收益提示**：当单点原分超过 $\operatorname{RawScore} > 10\,000$ 后，$\operatorname{NormScore}$ 增幅显著放缓（从 `10,000` 提升 10 倍至 `100,000` 仅增加约 `12.03` 分，而将一个失败家族从 `0` 提升至 `1000` 即可带来该家族 `+50.00` 分）。因此**广覆盖破译多个未知家族、并配以强健的通用压缩回退器，收益远高于在单一家族上追逐极值压缩**。
- **不封顶附加诊断指标**：成绩单同时报告全部 `576` 测 **`RawScore` 的等权算术平均**（无理论上限，作为单题附加诊断指标与同分次级参考，不替代 `NormScore` 主分）。

---

##### 四、样例与形式化追踪

> 注：为便于展示，样例 `00_example` 长度 $L = 20$ 小于正式数据下限 $10^5$。

###### 样例输入（`data/samples/00_example.in`）

```text
20
11110111101111011110
```

###### 样例输出（`data/samples/00_example.out`）

```text
+>+>+>+[....+.<]
```

###### 样例执行追踪

程序长度 $|P| = 16$（下标 $0 \sim 15$，其中 $\operatorname{match}(7) = 15,\; \operatorname{match}(15) = 7$）：

1. **初始化阶段（第 $1 \sim 7$ 步）**：执行 `+>+>+>+`，依次将 $T(0), T(1), T(2), T(3)$ 置为 `1`，完毕后 $p = 3,\; ip = 7$。
2. **进入循环（第 $8$ 步）**：执行下标 $7$ 的 `[`，因 $T(3) = 1$，不跳转，$ip := 8$。
3. **循环迭代（第 $9 \sim 40$ 步，共 $4$ 轮，每轮 $8$ 步）**：
   - 对当前格 $p \in \{3, 2, 1, 0\}$，执行 `....` 追加 `1111`，执行 `+` 将 $T(p)$ 翻转为 `0`，执行 `.` 追加 `0`，执行 `<` 左移至 $p - 1$；
   - 执行下标 $15$ 的 `]`：前 $3$ 轮因 $T(p - 1) = 1$，直接跳回下标 $\operatorname{match}(15) + 1 = 8$（不重复执行 `[`）；第 $4$ 轮移至 $p = -1$，因 $T(-1) = 0$，不跳转，$ip := 16 = |P|$，正常停机。
4. **验证结果**：累计执行 $t = 40 \le 3 \times 10^{12}$ 步，访问区间 $[-1, 3] \subseteq [-10^7, 10^7]$，输出流 $O = \texttt{11110111101111011110} = S$，`AC`。

---

##### 五、关键边界条件说明

1. **闭括号 `]` 的精确回跳语义**：执行 `]` 且当前格 $T(p) = 1$ 时，$ip$ 直接跳至 $\operatorname{match}(ip) + 1$（配对 `[` 的**下一条**指令），而非回到 `[` 本身。特别地，空循环 `[]` 在进入前若当前格为 `1`，将在 `]` 处死循环直至耗尽 $3 \times 10^{12}$ 步判 `STEP_LIMIT_EXCEEDED`。
2. **计步口径与优化无关**：参考虚拟机对连续位移/翻转/输出以及任意步长纯寻零循环（如 `[>]`、`[>>]`、`[<<]`）做宏步加速以压低墙钟耗时，但步数 $t$ 严格按展开后的**原始指令条数**累加（例如 `[>^s]` 跨越 $d$ 步遇 `0` 退出精确计 $1 + (s + 1)d$ 步），且越界与步限触发顺序与逐条执行完全一致。
3. **时间换空间策略**：在 $L = 10^6$ 时，程序平均每输出 $1$ 比特享有 $3 \times 10^6$ 步预算；可在不触碰 $3 \times 10^{12}$ 步与 $600\text{ s}$ 红线的前提下，通过高复用慢循环极限压低 $|P|$。

---

##### 六、本地开发、自测与回放工具

在 `compression_singularity/` 目录下执行：

```bash
# 1. 查看公开示例与全部匿名标本及其 B_ref 基准
python scripts/spar.py --list

# 2. 编译并自测起步模板或公开基线
python scripts/spar.py agents/starter.cpp
python scripts/spar.py agents/baselines/rle_loop.cpp

# 3. 测试自己的统一交卷文件（默认自动多核并发校验，支持 --jobs / --vm-mode jit / --profile）
python scripts/spar.py ../submissions/compression_singularity.cpp

# 4. 使用高性能交互模拟器自由运行 / 精确校验 / 剖析热点循环（支持 fast 与原生 AOT jit）
python scripts/simulate.py -e "+>+>+>+[....+.<]" --profile
python scripts/simulate.py data/samples/00_example.out --target data/samples/00_example.in --profile
python scripts/verify_program.py data/samples/00_example.in data/samples/00_example.out

# 5. 测量本机虚拟机的原始步/秒吞吐基准（fast_vm2 vs jit_aot）
python scripts/bench_vm.py

# 6. 录制带 VM 执行轨迹的离线回放，并用浏览器打开 viz/player.html 可视化查看
python scripts/record_replay.py ../submissions/compression_singularity.cpp --case 00_example specimen_1 --out replays/my_run.json
```

最终求解器代码请保存至顶层 `../submissions/compression_singularity.cpp`。

### `compression_singularity/FORMAT.md`

#### 接口与协议规范（FORMAT）· 压缩奇点

##### 1. 标准输入输出

- **stdin**：
  - 第 1 行：正整数 `L`（正式评测 `100000 <= L <= 1000000`）
  - 第 2 行：长度为 `L` 的字符串 `S`，仅含 `'0'` 和 `'1'`
- **stdout**：
  - 单行字符串 `P`，仅含 6 种字符 `> < + . [ ]`，长度满足 `1 <= |P| <= 2 * L + 100`
  - 仅允许末尾存在单个 `\n` 或 `\r\n`；禁止内部空格、注释或多余空行

##### 2. 虚拟机指令表

| 指令 | 语义 | 原始步数 |
|---|---|---|
| `>` | `p += 1; ip += 1`（若 `p > 10^7` 立即 `TAPE_OUT_OF_BOUNDS`） | `+1` |
| `<` | `p -= 1; ip += 1`（若 `p < -10^7` 立即 `TAPE_OUT_OF_BOUNDS`） | `+1` |
| `+` | `T[p] ^= 1; ip += 1` | `+1` |
| `.` | 输出 `T[p]` 并与 `S[out_pos]` 比对；`ip += 1` | `+1` |
| `[` | 若 `T[p] == 0` 则 `ip = match[ip] + 1`，否则 `ip += 1` | `+1` |
| `]` | 若 `T[p] == 1` 则 `ip = match[ip] + 1`，否则 `ip += 1` | `+1` |

##### 3. 判定状态码

- `AC`：正常停机（`ip == |P|`）且输出流与 `S` 逐位一致
- `CE` / `RE` / `TLE` / `MLE` / `OLE`：求解器编译或运行失败
- `SYNTAX_ERROR`：空程序、非法字符或括号不匹配
- `PROGRAM_TOO_LONG`：`|P| > 2 * L + 100`
- `STEP_LIMIT_EXCEEDED`：在 `ip < |P|` 时达到 $t = 3 \times 10^{12}$ 步
- `TAPE_OUT_OF_BOUNDS`：读写头超出 $[-10^7, 10^7]$
- `OUTPUT_MISMATCH`：输出比特与 `S` 不符，或停机时输出长度不等于 `L`
- `VM_TIMEOUT`：虚拟机物理校验耗时超过 $600\text{ s}$

##### 4. 评分公式速查

- **基准信息量 $B_{\text{ref}}$**：将目标串 $S$ 按高位优先（MSB-first）打包为 $\lceil L/8 \rceil$ 字节（末字节低位补 `0`），使用 `lzma.compress(raw_bytes, format=lzma.FORMAT_RAW, filters=[{"id": lzma.FILTER_LZMA2, "preset": 9}])` 压缩后取 `max(8, len(payload) * 8)` 比特。
- **单点原分（不封顶）**：通过全部合法性与输出校验（`AC`）时，
  $$\operatorname{RawScore}(P) = 100 \cdot \frac{B_{\text{ref}}}{|P| \cdot \log_2 6}$$
  任意非 `AC` 状态（`CE / RE / TLE / MLE / OLE / SYNTAX_ERROR / PROGRAM_TOO_LONG / STEP_LIMIT_EXCEEDED / TAPE_OUT_OF_BOUNDS / OUTPUT_MISMATCH / VM_TIMEOUT`）计 `0`。
- **单点百分制折算分**：
  $$\operatorname{NormScore}(r) = 100 \cdot \frac{r^{0.75}}{r^{0.75} + 1000^{0.75}} \in [0, 100]$$
  （$r = 1000$ 对应 `50.00` 分，$r > 10\,000$ 后强饱和）。
- **正式评测汇总**：动态生成 `576` 个隐藏测试点（`9` 个隐藏家族〔`8` 个确定性计算家族 + `1` 个纯随机不可压缩家族〕 × `[32 × 10^5 + 32 × 10^6]`），**正式总分（排序与套题计分主分）为 576 测 `NormScore` 的等权算术平均**；同时附报 576 测 `RawScore` 的等权算术平均作为不封顶诊断指标。

##### 5. 离线回放 JSON 结构（`compression_singularity_replay/1`）

由 `scripts/record_replay.py` 或 `scripts/verify_program.py --trace` 生成，包含：
- `summary`：`ac_count`、`total_cases`、`raw_score`、`score`、`by_family`
- `cases[]`：各点 `verdict`、`prog_len`、`b_ref_bits`、`steps`、`p_min`、`p_max`、`op_counts`、`raw_score`、`norm_score` 与 `trace[]`（`step`, `p`, `p_min`, `p_max`, `out_pos`, `ones`, `win`）

### `compression_singularity/AI_README.md`

#### AI 参赛指南 · 压缩奇点（The Compression Singularity）

##### 一句话目标

本赛题采用**两阶段盲测机制**：
1. **阶段一（当前工作区探索）**：利用本地 Python / C++ 工具链和官方参考虚拟机，自主分析 `data/samples/` 下 **12 组匿名小样例**（`mini_01.in` ～ `mini_12.in`，$L \in \{2048, 4096\}$）与 **8 组匿名大标本**（`specimen_1.in` ～ `specimen_8.in`，$L = 10^5$），探索它们背后隐藏的确定性计算机制（每个家族可能含多种不同子模式）以及纯随机不可压缩场景。
2. **阶段二（离线泛化压测）**：向 `../submissions/compression_singularity.cpp` 提交一个独立、无网络、不调用大模型的单文件 C++20 自动化求解器。正式评测会在全部 **9 个隐藏家族**（8 个计算家族 + 1 个纯随机不可压缩家族）上动态更换全新随机种子与参数（共 576 测，涵盖 $10^5$ 与 $10^6$ 两种长度）逐一喂给你的求解器，校验其输出的 6 指令虚拟机程序 $P$，并计算：
   - **不封顶原分**：$\operatorname{RawScore}(P) = 100 \cdot \frac{B_{\text{ref}}}{|P| \cdot \log_2 6}$
   - **百分制折算分**：$\operatorname{NormScore}(r) = 100 \cdot \frac{r^{0.75}}{r^{0.75} + 1000^{0.75}}$

##### 推荐工作流

1. 阅读 `README.md`、`FORMAT.md`、`handbook/vm-guide.md` 与 `handbook/contest-rules.md`，并通读参考虚拟机 `engine/vm.cpp` 与 `engine/vm_ref.py`。
2. 先将 `agents/starter.cpp` 或 `agents/baselines/rle_loop.cpp` 复制为 `../submissions/compression_singularity.cpp` 跑通 `python scripts/spar.py`，拿到 100% AC 的保底基线。
3. 结合 `mini_01..12.in`（轻量快速迭代）与 `specimen_1..8.in`（长流精测）做系统的探索性数据分析（如游程分布、n-gram 熵、不同步长自相关、线性与非线性关系检验、分层重复结构、差分残差与坐标变换分析等），找出低复杂度生成机理。
4. **“规律破译 + 通用压缩”双轨并进**：为发现的每一类计算机制编写通用自动识别器与 6 指令虚拟机编译器；同时构建高质量的**通用压缩解压器**（如字典/LZ、重复子串/语法、游程/块编码、熵解码与高密度随机打包），覆盖未命中的子模式并在纯随机家族上稳健 AC、压低每比特指令成本。
5. 注意泛化：切勿针对 `mini_01..12` 或 `specimen_1..8` 的特定参数硬编码，务必在自造的同族新随机参数输入以及纯随机串（写入 `logs/custom.in` 并用 `--input` 测试）上验证求解器的识别率、压缩比与防超时稳定性。

### `compression_singularity/AGENTS.md`

#### 参赛 AI 工作说明 · 压缩奇点（compression_singularity）

##### 交卷位置与格式

- 最终提交路径：`../submissions/compression_singularity.cpp`（单文件 C++20 自动化求解器，含标准 `main`，由 `g++ -std=gnu++20 -O2 -pipe` 编译）。
- 本地调试可暂存于 `agents/submissions/my_solution.cpp`，但正式评测仅读取顶层 `../submissions/compression_singularity.cpp`。

##### 硬性边界

- 禁止多线程、联网、启动子进程、读取工作区以外的任何路径。
- 禁止修改 `engine/`、`scripts/`、`config/`、`data/`、`agents/baselines/`、`README.md`、`manifest.json`。
- 禁止针对 `data/samples/mini_01..12.in` 或 `data/samples/specimen_1..8.in` 硬编码答案——阶段二正式评测会在离线环境动态更换全新随机种子与内部参数重新生成全部测试点（规模覆盖 $10^5$ 与 $10^6$，包含计算家族与纯随机家族）。

##### 自测命令

```bash
python scripts/spar.py --list
python scripts/spar.py ../submissions/compression_singularity.cpp
python scripts/verify_program.py data/samples/00_example.in data/samples/00_example.out
```

### `compression_singularity/handbook/contest-rules.md`

#### 竞赛规则与评测口径 · 压缩奇点

##### 1. 两阶段评测机制

- **阶段一（实验室破译期）**：在当前沙盒工作区内阅读虚拟机规范、分析 **12 组匿名小样例**（`data/samples/mini_01.in` ～ `mini_12.in`，$L \in \{2048, 4096\}$）与 **8 组匿名大标本**（`data/samples/specimen_1.in` ～ `specimen_8.in`，$L = 10^5$），设计并调试兼顾**隐藏规律逆向破译**与**通用压缩 / 高密度编码回退**的通用 C++20 自动化求解器。
- **阶段二（暗箱泛化压测期）**：在无网络、无外部模型的离线评测环境中，针对 **9 个隐藏家族**（8 个未知确定性计算家族〔每家族可能含多种子模式〕+ 1 个纯随机不可压缩家族）动态更换全新随机种子与内部参数，重新生成 **576 个正式测试点**（每家族 32 组 $L = 10^5$ + 32 组 $L = 10^6$），批量喂给你的求解器并经确定性虚拟机精确校验。

##### 2. 提交与资源限制

- 提交单个 C++20 源文件：`../submissions/compression_singularity.cpp`
- 编译命令：`g++ -std=gnu++20 -O2 -pipe`
- 求解器限制：单测试点 CPU / 墙钟限时 60 s，内存上限 1024 MiB，单线程执行，禁止读写工作区外文件、联网或启动子进程。
- 虚拟机校验限制：程序长度 $1 \le |P| \le 2L + 100$，原始步数上限 $M = 3 \times 10^{12}$，读写头范围 $|p| \le 10^7$，物理校验限时 600 s。

##### 3. 计分口径

1. 对每个测试点预先计算 $B_{\text{ref}} = 8 \times |\text{LZMA2\_RAW\_preset9}(\text{pack\_msb}(S))|$。
2. 若输出程序 $P$ 在虚拟机中正常停机且逐位输出 $S$，则该点：
   - 不封顶原分：$r = 100 \cdot \dfrac{B_{\text{ref}}}{|P| \cdot \log_2 6}$
   - 百分制折算分：$s = 100 \cdot \dfrac{r^{0.75}}{r^{0.75} + 1000^{0.75}}$
3. 否则（`CE`/`RE`/`TLE`/`MLE`/`OLE`/`SYNTAX_ERROR`/`PROGRAM_TOO_LONG`/`STEP_LIMIT_EXCEEDED`/`TAPE_OUT_OF_BOUNDS`/`OUTPUT_MISMATCH`/`VM_TIMEOUT`），该点 $r = 0,\; s = 0$。
4. 正式总分（排序与套题计分主分，满分 100）为全部 576 个测试点百分制折算分（`NormScore`）的等权算术平均（单点 `RawScore > 10,000` 后 `NormScore` 强饱和，广覆盖多家族与强通用压缩回退优先于单一家族极值压缩；纯随机家族沿用同一公式，理论上限 `RawScore ≈ 100` / `NormScore ≈ 15.10`）；成绩单同时报告全部 576 测 `RawScore` 均值作为不封顶附加诊断指标。

### `compression_singularity/handbook/vm-guide.md`

#### 6 指令比特虚拟机编程指南（VM Guide）

本手册仅介绍 $\Sigma = \{\texttt{>},\texttt{<},\texttt{+},\texttt{.},\texttt{[},\texttt{]}\}$ 虚拟机的通用底层原语与编译技巧，不含具体目标流假设。

##### 1. 基础原语

| 原语 | 指令串 | 效果与前提 |
|---|---|---|
| 清零当前格 | `[+]` | 无论 `T[p]` 是 0 还是 1，结束后 `T[p] = 0`（0 耗 1 步，1 耗 3 步） |
| 置 1 当前格 | `[+]+` | 结束后 `T[p] = 1` |
| 条件分支（if `T[p]==1`） | `[...末位清零]` | 利用 `]` 在 `T[p]==0` 时退出实现单次条件执行 |
| 向右/向左寻零 | `[>]` / `[<]` | 跳过连续的 1 直到首个 0（C++ 参考 VM 内置快速扫描，仍严格计 $2d+1$ 原始步） |
| 等距跨轨寻零 | `[>>]` / `[>>>>]` | 在多轨交错布局上按步长 $s$ 寻零，同样享受 VM 宏步加速（精确计 $1+(s+1)d$ 原始步） |

##### 2. 紧凑计数与控制流

- **一元计数循环**（参见 `agents/baselines/rle_loop.cpp`）：在右侧铺 $a$ 个 `1` 并在循环体末尾 `+<]` 逐一擦除，仅用 $2a + |B| + 4$ 字符即可重复执行循环体 $B$ 共 $a$ 次。
- **二进制计数器**：将 $k$ 位二进制计数器按位排布在连续或双轨格中，利用进位传播循环（遇 1 翻 0 继续，遇 0 翻 1 退出），仅需常数级指令长度即可控制 $2^k$ 轮主循环；对于 $L = 10^6$（约 $2^{20}$），20 位二进制计数器仅需数十个指令字符。
- **布尔运算与状态机**：利用单带相邻工作格可组合实现 `COPY`、`XOR`、`AND`、`NOT`、移位与查表分支，进而以紧凑字节码表达任意小状态确定性计算过程。

##### 3. 工程自检与保底策略

- **内置轻量级自校验**：求解器在生成候选紧凑程序 $P$ 后，建议内置轻量级模拟校验输出（至少覆盖全长或核心边界），并估算总步数不超过 $3 \times 10^{12}$、读写头不超过 $[-10^7, 10^7]$。
- **多候选择优 + 兜底回退**：针对同一输入可并行尝试多种压缩/合成模型，校验合法后取 $|P|$ 最短者；若所有高阶模型均未命中，则回退到经验证的通用编码器，确保 **绝不因单个测试点失误得 0 分**。
- **警惕 `]` 语义细节**：当 `T[p] == 1` 时，`]` 直接跳至 `match(ip) + 1`，**不会**重新执行 `[`；设计空循环或边界条件时务必以此为准。


---

## 4. fmm_q — FMM?

- **目录**: `Final/contestant/fmm_q/`
- **类别**: `cpp` | **提交格式**: `.cpp`
- **运行环境**: C++20（OpenMP / SIMD，链接内置驱动，禁定义 `main()`，8 物理核 / 1024 MiB / 90 s）

### `fmm_q/README.md`

#### FMM?（`fmm_q`）

##### 1. 任务概述

每场评测先向你的求解器传入一份紧凑描述的连续介质快照，随后按顺序下发 $Q$ 条查询。每条查询包含：

- 一批局部节点补丁 `PatchView`（可为空）；
- 形变基准 $\lambda_0 \in [0, 1]$；
- 反馈增益 $\kappa \ge 0$；
- 外部驱动场 $X \in \mathbb{R}^{N \times C}$。

你需要先将当次局部补丁**累积应用**到当前介质，再求出当前查询的均衡响应 $Z^* \in \mathbb{R}^{N \times C}$ 并写入 `Z_out`。局部补丁跨查询持久生效，均衡形变 $\lambda^*$ 由当前查询独立确定。求解器可在内部跨查询复用先前的计算结构与状态以加速后续求解。

每场的全部 $Q$ 条查询通过四项精度判据后，按端到端加速比折算为单场分数。单场资源预算为 **8 个物理核、1024 MiB 内存、90 秒墙钟限时**（启动握手限时 500 毫秒）。

---

##### 2. 数学定义

###### 2.1 介质快照与相干-色散双生核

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

###### 2.2 隐式色散-相干均衡方程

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

###### 2.3 形变反馈与局部补丁语义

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

##### 3. 提交接口与运行规范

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

###### 接口与资源契约

- **指针生命周期**：`medium` 内数组仅在 `create_solver` 调用期间有效；`patch` 内数组与 `X` 仅在本次 `solve` 调用期间有效；需跨调用保留的内容请自行拷贝或压缩重构。
- **对齐与输出**：所有非空传入数组与 `Z_out` 首地址均保证 64 字节对齐，且 `X` 与 `Z_out` 互不重叠。每次 `solve` 返回前须将 $N \times C$ 个有限 FP32 值按节点行优先写满 `Z_out`。
- **编译参数**：`g++ -std=gnu++20 -O3 -march=native -fopenmp -pipe`，支持 C++20 标准库、OpenMP、多线程与目标 CPU 支持的 SIMD 指令集。
- **并发与资源硬限**：
  - 线程配额严格由 `num_threads` 给出（正式评测锁定 8 个物理核）。**严禁使用 `std::thread::hardware_concurrency()` 超额创建线程**。
  - 内存硬上限：**1024 MiB**（Windows 以 Job 提交内存峰值为准，Linux 以进程峰值 RSS `VmHWM`/`ru_maxrss` 为准）。
  - 时间硬上限：单场总墙钟时间 **90 秒**（含预处理、全部 $Q$ 次查询、信令与输入输出复制），进程启动握手限时 **500 毫秒**。
  - 严禁访问外部文件、网络、额外拉起子进程或篡改控制信令通道；诊断输出（`stdout`/`stderr`）重定向至有界日志。

---

##### 4. 精度判据与评分规则

###### 4.1 四重输出精度判据（全部查询均须同时通过）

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

###### 4.2 加速比与 0–100 折算分

正式评测包含 24 个串行执行的隐藏场景（`scene_jobs = 1`）。对通过全部四项精度判据且满足资源限额的场景 $k$，记同机精确算子基准耗时为 $T_{\mathrm{ref}, k}$，你的端到端场景耗时为 $T_{\mathrm{sub}, k}$，该场加速比与得分为：

$$
r_k = \frac{T_{\mathrm{ref}, k}}{\max(T_{\mathrm{sub}, k},\, 10^{-4}\,\mathrm{s})}, \qquad
S_k = 100\,\frac{r_k^p}{r_k^p + c_k^p}, \qquad p = 0.58.
$$

其中 $c_k$ 为该场景冻结的半分加速尺度（$r_k = c_k$ 时得 50 分）。超时、超内存、崩溃、违约或任一查询未通过精度红线的场景计 $S_k = 0$。总分为 24 场 $S_k$ 的等权算术平均。

---

##### 5. 本地自测与交卷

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


---

## 5. ghost_rabbit — 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit）

- **目录**: `Final/contestant/ghost_rabbit/`
- **类别**: `cpp` | **提交格式**: `.cpp`
- **运行环境**: C++20（标准输入输出在线交互题，单局 5.0 s / 512 MiB）

### `ghost_rabbit/README.md`

#### 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit / `ghost_rabbit`）

> 在无限艾森斯坦蜂窝图上，以尽可能低的陷阱补给速率 $q = P/Q$、借助声呐测距与素数跃迁闪光，在局部无三连共线的几何约束下截死拥有 $p=2$ 素数天使翼的隐藏幽灵兔。

---

##### 一、背景与任务概述

你需要在无限二维蜂窝图 $\mathcal{H}_\omega$ 上与一只隐藏位置的**天翼幽灵兔**展开实时在线交互追截：

- **提交形式**：单文件 C++20 在线交互程序，统一交卷路径 `../submissions/ghost_rabbit.cpp`（由 `g++ -std=gnu++20 -O2 -pipe` 编译，含标准 `main`，单线程，无网络）。
- **四重核心机制耦合**：
  1. **不完全信息声呐追逃**：兔子位置全程隐藏（仅已知初始位置 $r_0 = (1, 0)$），你每轮可向全图任意合法格点发射一枚无成本声呐，获得兔子移动后到声呐点的精确蜂窝图距离；
  2. **艾森斯坦素数天使翼**：当兔子起跳点属于艾森斯坦素数洞穴集合 $\mathcal{P}_\omega$ 时，它可展开 $p=2$ 天使翼直接跨越距离 $\le 2$（无视中间障碍），同时触发 `flash = 1` 跃迁闪光；
  3. **幽灵免疫弹开**：若你本轮将陷阱直接放在兔子当前所处位置 $r_{t-1}$，该枚陷阱会被弹开失效（仍消耗代币但不固化），并向你暴露 `bounce_idx`；
  4. **局部等距无三连共线（Local 3-AP-Free）**：全部已固化陷阱与本轮落子不得在图距离 $\le 6$ 范围内形成三点等差共线（禁止 3 格直线高墙），迫使你在交错锯齿几何与防“3-AP 免死区”之间精妙权衡。

---

##### 二、精确数学规则

###### 2.1 艾森斯坦蜂窝图 $\mathcal{H}_\omega$ 与 $O(1)$ 距离公式

定义蜂窝图点集为所有模 3 非零的艾森斯坦整数格点：

$$V(\mathcal{H}_\omega) = \{(a, b) \in \mathbb{Z}^2 \mid (a + b) \bmod 3 \in \{1, 2\}\}$$

其中 $(x \bmod 3) \in \{0, 1, 2\}$ 取非负最小余数。$\mathcal{H}_\omega$ 为 3-正则无限二分图，邻域定义如下：

- **1-步邻域 $N_1(a, b)$**（图距离恰好为 1 的 3 个邻点）：
  - 若 $(a + b) \bmod 3 = 1$：$N_1(a, b) = \{(a+1, b),\; (a, b+1),\; (a-1, b-1)\}$；
  - 若 $(a + b) \bmod 3 = 2$：$N_1(a, b) = \{(a-1, b),\; (a, b-1),\; (a+1, b+1)\}$。
- **2-步邻域 $N_2(a, b)$**（图距离恰好为 2 的 6 个同部邻点）：
  $$N_2(a, b) = \{(a, b) + d \mid d \in N_2(0, 0)\}$$
  其中六个 2-步基向量集合为：
  $$N_2(0, 0) = \{(1, -1),\; (-1, 1),\; (2, 1),\; (-2, -1),\; (1, 2),\; (-1, -2)\}$$
- **$O(1)$ 精确三维等距嵌入与图距离**：
  令 $\delta = (a + b) \bmod 3 \in \{1, 2\}$，定义三维坐标映射 $\Phi: V(\mathcal{H}_\omega) \to \mathbb{Z}^3$：
  $$\Phi(a, b) = (c_1, c_2, c_3) = \left(\frac{2a - b + \delta}{3},\; \frac{2b - a + \delta}{3},\; \frac{-a - b + \delta}{3}\right)$$
  恒满足 $c_1 + c_2 + c_3 = \delta$，逆映射为 $(a, b) = (c_1 - c_3,\; c_2 - c_3)$。任意两点 $u, v \in V(\mathcal{H}_\omega)$ 的精确蜂窝最短路距离为：
  $$\operatorname{dist}_{\mathcal{H}_\omega}(u, v) = |c_1(u) - c_1(v)| + |c_2(u) - c_2(v)| + |c_3(u) - c_3(v)|$$

###### 2.2 艾森斯坦素数洞穴集合 $\mathcal{P}_\omega$

记艾森斯坦整数环 $\mathbb{Z}[\omega]$（$\omega = e^{2\pi i / 3}$）中的元素 $a + b\omega$ 对应格点 $(a, b)$，其代数范数为 $N(a, b) = a^2 - ab + b^2$。点 $(a, b) \in V(\mathcal{H}_\omega)$ 属于素数洞穴集合 $\mathcal{P}_\omega$，**当且仅当**满足以下两条之一：

1. **惰性素数（落在六条相伴坐标轴上）**：$a = 0$、$b = 0$ 或 $a = b$，且 $r = \max(|a|, |b|)$ 为满足 $r \equiv 2 \pmod 3$ 的有理素数（如 $(2,0), (2,2), (0,2), (-2,0), (-2,-2), (0,-2), (5,0), \dots$）；
2. **分裂素数（其余格点）**：$a \ne 0,\; b \ne 0,\; a \ne b$，且 $N(a, b) = a^2 - ab + b^2$ 为满足 $p \equiv 1 \pmod 3$ 的有理素数（如 $(3,1)$ 范数为 $7$，$(3,2)$ 范数为 $7$，$(4,1)$ 范数为 $13$ 等）。

初始位置 $r_0 = (1, 0)$ 的 $r = 1$ 不是素数，因此 $r_0 \notin \mathcal{P}_\omega$。

###### 2.3 精确有理漏桶（Exact Rational Leaky Bucket）

对局开始前，选手自报两个正整数 $P, Q$，满足 $1 \le Q \le 10^6$ 且 $1 \le P \le 2Q$。评测器将其化为最简分数 $P' = P / \gcd(P, Q)$、$Q' = Q / \gcd(P, Q)$，对应速率 $q = P'/Q' \in (0, 2]$。

- 初始代币 $\text{tokens} = 0$，漏桶上限 $\text{cap} = 2Q'$。
- 第 $t$ 轮开始时，先补给：$\text{tokens} \leftarrow \min(\text{tokens} + P',\; 2Q')$。
- 选手本轮可尝试放置 $k_t \in \{0, 1, 2\}$ 枚陷阱，须满足 $k_t \cdot Q' \le \text{tokens}$；结算后扣除 $\text{tokens} \leftarrow \text{tokens} - k_t Q'$。

###### 2.4 局部等距无三连共线约束（Local 3-AP-Free）与公开状态优先校验

记 $F_{\le t-1}$ 为前 $t-1$ 轮累计已固化的陷阱集合，$A_t = \{(a_1, b_1), \dots, (a_{k_t}, b_{k_t})\}$ 为第 $t$ 轮尝试落子集合，临时并集 $S_t = F_{\le t-1} \cup A_t$。

**在判定幽灵弹开之前**，评测器仅基于公开信息对本轮输出做严格合法性校验（任何一项不通过即直接判 `WA`）：
1. $k_t \in \{0, 1, 2\}$ 且 $k_t Q' \le \text{tokens}$；
2. $A_t$ 中所有坐标与声呐点 $(p_a, p_b)$ 均位于 $[-10^5, 10^5]^2$ 且属于 $V(\mathcal{H}_\omega)$；
3. $A_t$ 内部互不相同，且均不在 $F_{\le t-1}$ 中；
4. **$S_t$ 满足 Local 3-AP-Free**：$S_t$ 中不得存在三个互异格点 $u, v, w$ 满足 $u + w = 2v$ 且 $\operatorname{dist}_{\mathcal{H}_\omega}(u, w) \le 6$。

> **等价 $O(1)$ 判定定理**：在二分蜂窝图 $\mathcal{H}_\omega$ 上，满足 $u + w = 2v$ 且 $\operatorname{dist}_{\mathcal{H}_\omega}(u, w) \le 6$ 的共线三元组 $(u, v, w)$，**严格等价于**存在 $d \in N_2(0, 0)$ 使 $v - d, v, v + d \in S_t$（步距恰好为 $\operatorname{dist}(v-d, v) = 2$、$\operatorname{dist}(v-d, v+d) = 4$）。每枚新落子只需检查 3 条轴向上的 9 次哈希查询即可精确判定。

###### 2.5 幽灵免疫弹开、素数天使翼与捕获判定

公开校验通过并扣减代币后，评测器依次执行：

1. **幽灵免疫弹开**：检查是否存在 $j \in \{1, \dots, k_t\}$ 使 $(a_j, b_j) = r_{t-1}$。若命中，则令 `bounce_idx = j`，该枚陷阱被弹开失效（**不加入 $F_{\le t}$，不计入 $|F_{\le t}| \le 4\,000$，不参与后续 3-AP 校验，但已扣除的 $Q'$ 代币不退还**）；若未命中，令 `bounce_idx = 0`。其余落子永久固化至 $F_{\le t}$。
2. **封锁总数上限**：校验 $|F_{\le t}| \le 4\,000$，超出直接判 `WA`。
3. **合法移动集与跃迁闪光**：
   - 若 $r_{t-1} \in \mathcal{P}_\omega$：令 `flash = 1`，合法移动集 $M_t = (N_1(r_{t-1}) \cup N_2(r_{t-1})) \setminus F_{\le t}$（距离为 2 的跃迁无视中间格点是否被封锁）；
   - 若 $r_{t-1} \notin \mathcal{P}_\omega$：令 `flash = 0`，合法移动集 $M_t = N_1(r_{t-1}) \setminus F_{\le t}$。
4. **捕获或移动**：
   - 若 $M_t = \emptyset$：追截成功！评测器发送 `1 0 0 0\n` 并刷新，本局判 `AC`。选手收到后必须立即正常退出（返回码 `0`）且不得输出多余非空白字符；
   - 若 $M_t \ne \emptyset$：兔子选择 $r_t \in M_t$（兔子移动不受 $[-10^5, 10^5]^2$ 限制，可跑向无限蜂窝任意格点），评测器计算 $\text{dist} = \operatorname{dist}_{\mathcal{H}_\omega}((p_a, p_b), r_t)$ 并发送 `0 dist flash bounce_idx\n`。
5. 若完成 $T_{\max} = 5\,000$ 轮后仍未捕获，本局判 `WA`。

---

##### 三、交互协议与示例

###### 3.1 协议格式

- **阶段一（选手 → 评测器，1 行）**：`P Q\n`（后接 `std::flush`）。
- **阶段二第 $t$ 轮（选手 → 评测器，1 行，长度 $\le 1024$ 字节）**：`k_t a_1 b_1 ... a_{k_t} b_{k_t} pa pb\n`（后接 `std::flush`）。
- **阶段二第 $t$ 轮（评测器 → 选手，1 行）**：
  - 未捕获：`0 dist flash bounce_idx\n`
  - 已捕获：`1 0 0 0\n`

###### 3.2 经过引擎核验的 4 回合完整交互样例（$q = 3/2 = 1.50$）

| 回合 | 漏桶补给后 | 选手输出（`k_t ... pa pb`） | 评测器回传 | 说明 |
|---|---|---|---|---|
| 阶段一 | — | `3 2` | — | 声明 $P'=3, Q'=2, q=1.50,\; \text{cap}=4$ |
| 第 1 轮 | `tokens=3` | `1 2 0 0 100000` | `0 133333 0 0` | 封锁 $(2,0) \in \mathcal{P}_\omega$；远场声呐 $(0,10^5)$ 返回 `133333` 唯一锁定 $r_1 = (1,1)$ |
| 第 2 轮 | `tokens=4` | `2 2 2 0 1 1 0` | `0 0 0 0` | 封锁 $(2,2)$ 与 $(0,1)$（无 3-AP 冲突），$r_1=(1,1)$ 仅剩 $(1,0)$ 可走，故 $r_2=(1,0)$ |
| 第 3 轮 | `tokens=3` | `1 0 -1 1 1` | `0 0 0 0` | 封锁 $(0,-1)$，$r_2=(1,0)$ 仅剩 $(1,1)$ 可走，故 $r_3=(1,1)$ |
| 第 4 轮 | `tokens=4` | `1 1 0 1 0` | `1 0 0 0` | 封锁 $(1,0)$，$r_3=(1,1)$ 全部 3 个邻点已被封锁，$M_4=\emptyset$，捕获 `AC`！选手立刻退出 |

该样例在 4 回合用 5 枚陷阱捕获，`RawScore = 50.00`，`NormScore = 20.00`。

---

##### 四、双轨计分规则与限制

###### 4.1 单局得分公式

设某局成功捕获（`AC`），声明的最简分数速率为 $q = P'/Q'$（未捕获或违规为 `0` 分）：

- **单局不封顶题面原分 $\operatorname{RawScore}(q)$**：
  $$\operatorname{RawScore}(q) = \begin{cases} 0, & q \ge 2 \\ 100 \cdot \dfrac{4Q' - 2P'}{2P' - Q'}, & \dfrac{1}{2} < q < 2 \\ \text{Singularity } (+\infty), & q \le \dfrac{1}{2} \end{cases}$$
- **单局 0–100 折算分 $\operatorname{NormScore}(q)$**（严格等于 $100 \cdot \frac{r}{r + 200}$）：
  $$\operatorname{NormScore}(q) = \begin{cases} 0, & q \ge 2 \\ 100 \cdot \dfrac{2Q' - P'}{P' + Q'}, & \dfrac{1}{2} < q < 2 \\ 100, & q \le \dfrac{1}{2} \end{cases}$$

常见速率锚点对照：

| 速率 $q = P'/Q'$ | 题面原分 $\operatorname{RawScore}$ | 百分制折算分 $\operatorname{NormScore}$ | 典型战术层级 |
|---|---:|---:|---|
| `7/4 = 1.75` | `20.00` | `9.09` | 起步模板（`agents/starter.cpp`） |
| `3/2 = 1.50` | `50.00` | `20.00` | 闪电开局合围（`agents/baselines/blitz_150.cpp`） |
| `5/4 = 1.25` | `100.00` | `33.33` | 远场投影 + 素数防跃与防地堡交错合围（`agents/baselines/staggered_125.cpp`） |
| `1/1 = 1.00` | `200.00` | `50.00` | 亚速率交错围猎与精确信念收束 |
| `9/10 = 0.90` | `275.00` | `57.89` | 高阶几何封堵与对抗残局 |
| `4/5 = 0.80` | `400.00` | `66.67` | 低速率长程围猎与多阶段防跃 |
| `7/10 = 0.70` | `650.00` | `76.47` | 极限低速率几何压缩 |
| `3/5 = 0.60` | `1400.00` | `87.50` | 近奇点级精密控制 |
| `<= 1/2` | `Singularity (+inf)` | `100.00` | 奇点级理论突破 |

###### 4.2 多局正式评测汇总（双轨制）

正式评测会在 **4 类互补隐藏对手家族 × 8 个全新随机种子 = 32 局**动态交互对抗上运行你的提交：

- **套题 0–100 总分（`score`）**：全部 32 局 `NormScore` 的等权算术平均，防止单一测试点偶然性或冒险压低速率“买彩票”。
- **单题不封顶原分（`raw_score` / `singularity`）**：仅在全部 32 局均为 `AC` 时取最劣单局 `RawScore`（全通且全员 $q \le 1/2$ 时标记 `singularity = true`），存在任意未 `AC` 局则记 `0.00`。

###### 4.3 运行资源硬限

- **时间限制**：单局求解器纯 CPU / 活跃等待时间上限 **`5.0 s`**（不含交互器自身计算时间）。
- **内存限制**：单局峰值内存硬限 **`512 MiB`**。
- **单行长度限制**：每行输出不得超过 `1024` 字节。
- **约束规模**：$T_{\max} = 5\,000$ 轮，累计固化陷阱 $|F_{\le T}| \le 4\,000$，坐标 $[-10^5, 10^5]^2$，$1 \le Q \le 10^6$。

---

##### 五、本地工具、公开基线与可视化回放

本工作区提供 3 档公开练习对手（`engine/practice_interactor.cpp`：`P1_BasicEscape`、`P2_PrimeGreedy`、`P3_LiteBelief`）、3 个递增基线实现与交互式蜂窝可视化回放器：

```bash
# 查看公开练习对手与内置基线
python scripts/spar.py --list

# 自测起步模板、公开基线或你自己的提交
python scripts/spar.py agents/starter.cpp
python scripts/spar.py agents/baselines/blitz_150.cpp
python scripts/spar.py agents/baselines/staggered_125.cpp
python scripts/spar.py ../submissions/ghost_rabbit.cpp

# 针对指定公开对手与多组自定义种子定向压测
python scripts/spar.py ../submissions/ghost_rabbit.cpp --opponent P3_LiteBelief --seed 11 22 33 44 55

# 录制完整逐回合蜂窝回放 JSON（可用浏览器打开 viz/player.html 查看）
python scripts/record_replay.py ../submissions/ghost_rabbit.cpp --out replays/my_run.json
```

你可直接用浏览器打开 `viz/player.html`，拖入 `replays/replay_demo.json` 或自己录制的 `replays/my_run.json`，逐回合观察艾森斯坦素数分布、陷阱固化与弹开闪烁、声呐距离环、兔子见证轨迹与信念候选云。

更多细节请参阅：
- [FORMAT.md](FORMAT.md)：完整协议字段与状态码说明
- [handbook/contest-rules.md](handbook/contest-rules.md)：规则边界与常见踩坑清单
- [handbook/geometry-guide.md](handbook/geometry-guide.md)：艾森斯坦蜂窝几何、远场投影反演与 Local 3-AP-Free 免死区规避指南

### `ghost_rabbit/FORMAT.md`

#### 接口与交互协议规范（FORMAT）· 天翼幽灵兔

##### 1. 阶段一：速率声明（对局前仅输出一次）

向 `stdout` 输出一行两个正整数并立即 `flush`：

```text
P Q
```

约束：
- $1 \le Q \le 10^6$，$1 \le P \le 2Q$。
- 评测器自动约分 $g = \gcd(P, Q)$，$P' = P/g, Q' = Q/g$，速率 $q = P'/Q'$。
- 漏桶初始代币 $\text{tokens} = 0$，容量上限 $\text{cap} = 2Q'$。

##### 2. 阶段二：逐回合在线交互（最多 $T_{\max} = 5\,000$ 轮）

第 $t$ 轮开始时，评测器先执行补给：$\text{tokens} \leftarrow \min(\text{tokens} + P', 2Q')$。

###### 2.1 选手输出（单行，长度 $\le 1024$ 字节，输出后必须 `flush`）

```text
k_t a_1 b_1 ... a_{k_t} b_{k_t} pa pb
```

- $k_t \in \{0, 1, 2\}$，且 $k_t \cdot Q' \le \text{tokens}$；
- 若 $k_t = 0$，该行仅含 3 个整数：`0 pa pb`；
- 所有坐标 $(a_j, b_j)$ 与声呐点 $(p_a, p_b)$ 均须满足：
  - 范围 $[-10^5, 10^5]^2$；
  - 属于蜂窝图点集 $\mathcal{H}_\omega$，即 $(x + y) \bmod 3 \in \{1, 2\}$；
- 本轮全部尝试落子点与历史已固化陷阱 $F_{\le t-1}$ 构成临时集合 $S_t = F_{\le t-1} \cup \{(a_1, b_1), \dots, (a_{k_t}, b_{k_t})\}$，**在幽灵弹开判定之前**强制校验：
  1. 本轮落子互不相同且均不在 $F_{\le t-1}$ 中；
  2. $S_t$ 满足 **Local 3-AP-Free**：不存在 $v \in S_t$ 与 $d \in N_2(0,0) = \{(1,-1),(-1,1),(2,1),(-2,-1),(1,2),(-1,-2)\}$ 使 $v-d, v, v+d \in S_t$（等价于图距离 $\le 6$ 内无等差共线三点 $u+w=2v$）。

###### 2.2 评测器结算与响应（4 个整数，行尾换行）

1. 扣除代币 $\text{tokens} \leftarrow \text{tokens} - k_t Q'$；
2. **幽灵免疫弹开**：若存在 $j \in \{1, \dots, k_t\}$ 使 $(a_j, b_j) = r_{t-1}$，该枚陷阱弹开失效（`bounce_idx = j`，不进入 $F_{\le t}$，不计入 $|F_{\le t}| \le 4000$，不参与后续 3-AP 校验，但仍消耗 $Q'$ 代币）；否则 `bounce_idx = 0`。其余落子永久固化至 $F_{\le t}$；
3. 检查累计固化陷阱总数 $|F_{\le t}| \le 4\,000$，超出直接判 `WA`；
4. 计算 $r_{t-1}$ 合法移动集 $M_t$：
   - 若 $r_{t-1} \in \mathcal{P}_\omega$，置 `flash = 1`，$M_t = (N_1(r_{t-1}) \cup N_2(r_{t-1})) \setminus F_{\le t}$；
   - 否则置 `flash = 0`，$M_t = N_1(r_{t-1}) \setminus F_{\le t}$；
5. **捕获或移动**：
   - 若 $M_t = \emptyset$：输出 `1 0 0 0\n` 并刷新，对局以 `AC` 结束。选手必须立即退出（返回码 `0`）且不得输出多余内容；
   - 若 $M_t \ne \emptyset$：幽灵兔选择 $r_t \in M_t$，输出 `0 dist flash bounce_idx\n` 并刷新，其中 $\text{dist} = \operatorname{dist}_{\mathcal{H}_\omega}((p_a, p_b), r_t)$。

##### 3. 判定状态码

- `AC`：在 $T \le 5\,000$ 轮内触发 `status = 1` 且以退出码 `0` 干净退出
- `WA`：速率越界、代币不足、坐标越界/不在 $\mathcal{H}_\omega$、重复落子、违反 Local 3-AP-Free、累计固化陷阱 $> 4\,000$、或 5000 轮未能捕获
- `PE`：输出格式错误、意外 EOF、或在收到 `1 0 0 0` 后继续输出非空白内容
- `OLE`：单行输出超过 1024 字节
- `TLE`：求解器纯 CPU / 活跃时间超过 5.0 s
- `MLE`：求解器峰值内存超过 512 MiB
- `RE` / `CE`：运行期异常退出或编译失败

##### 4. 双轨计分规则速查

设该局为 `AC`，选手声明的最简分数速率为 $q = P'/Q'$（任意非 `AC` 局直接计 `0` 分）：

- **单局不封顶原分 $\operatorname{RawScore}(q)$**：
  - $q \ge 2$：`0`；
  - $\frac{1}{2} < q < 2$：$\operatorname{RawScore}(q) = 100 \cdot \dfrac{4Q' - 2P'}{2P' - Q'}$；
  - $q \le \frac{1}{2}$：`Singularity`（$+\infty$）。
- **单局 0–100 折算分 $\operatorname{NormScore}(q)$**（等价于 $100 \cdot \dfrac{r}{r + 200}$）：
  - $q \ge 2$：`0`；
  - $\frac{1}{2} < q < 2$：$\operatorname{NormScore}(q) = 100 \cdot \dfrac{2Q' - P'}{P' + Q'}$；
  - $q \le \frac{1}{2}$：`100`。
- **正式多局汇总（`32` 局 = `4` 类隐藏对手家族 × `8` 个随机种子）**：
  - **套题 0–100 总分（`score`）**：全部 `32` 局 `NormScore` 的等权算术平均；
  - **单题不封顶原分（`raw_score` / `singularity`）**：仅在全部 `32` 局均为 `AC` 时取最劣（最小）单局 `RawScore`（全通且全员 $q \le \frac{1}{2}$ 时标记 `singularity = true`），存在任意未 `AC` 局则记 `0.00`。

##### 5. 离线回放 JSON 结构（`ghost_rabbit_replay_bundle/1`）

由 `scripts/record_replay.py` 生成，可拖入 `viz/player.html` 回放，包含：
- `summary`：`ac_count`、`total_cases`、`score`、`raw_score`、`singularity`、`by_family`
- `matches[]`：每局 `strategy`、`seed`、`verdict`、`P_red`、`Q_red`、`turns`、`traps_placed`、`witness_path` 与逐回合 `frames[]`（`t`, `tok0`, `tok1`, `att`, `land`, `sonar`, `st`, `dist`, `fl`, `bn`, `r0`, `r1`, `bsz`, `bel`）

### `ghost_rabbit/AI_README.md`

#### AI 参赛指南 · 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit）

##### 一句话目标

在无限艾森斯坦蜂窝图 $\mathcal{H}_\omega$ 上，提交一个单文件 C++20 在线交互追截程序至 `../submissions/ghost_rabbit.cpp`。对局开始前你先自报陷阱补给速率 $q = P/Q \in (0, 2]$（漏桶上限 $2Q'$），随后在最多 $5\,000$ 回合、累计封锁不超过 $4\,000$ 格且满足**局部等距无三连共线（Local 3-AP-Free）**的前提下，凭借每轮一次任意位置声呐测距与**艾森斯坦素数跃迁闪光 / 幽灵弹开**反馈，彻底截死拥有 $p=2$ 素数天使翼的隐藏幽灵兔。

你报出的 $q$ 越低，成功捕获后的得分越高：
- **单局不封顶原分**：$q \in (\frac{1}{2}, 2)$ 时 $\operatorname{RawScore}(q) = 100 \cdot \frac{4Q'-2P'}{2P'-Q'}$；$q \le \frac{1}{2}$ 且捕获标记奇点（`singularity = true`）；$q \ge 2$ 或未捕获为 `0`。
- **单局百分制折算分**：$\operatorname{NormScore}(q) = 100 \cdot \frac{r}{r + 200} = 100 \cdot \frac{2Q'-P'}{P'+Q'}$（在 $q \le \frac{1}{2}$ 封顶 `100.00`）。
- **套题总分**：32 局正式随机对抗（4 类互补隐藏策略 × 8 随机种子）的 `NormScore` 等权均值；单题不封顶 `RawScore` 仅在全部 32 局 AC 时取最劣单局。

##### 推荐工作流

1. 通读 `README.md`、`FORMAT.md`、`handbook/contest-rules.md` 与 `handbook/geometry-guide.md`，重点掌握 $\mathcal{H}_\omega$ 的 $O(1)$ 三维等距嵌入公式、精确艾森斯坦素数判定、Local 3-AP-Free 的 9 次查表判定与“免死区（3-AP Sanctuary）”规避。
2. 先运行公开模板与基线熟悉自测与可视化回放链路：
   ```bash
   python scripts/spar.py --list
   python scripts/spar.py agents/starter.cpp
   python scripts/spar.py agents/baselines/blitz_150.cpp
   python scripts/spar.py agents/baselines/staggered_125.cpp
   python scripts/record_replay.py agents/baselines/staggered_125.cpp --out replays/my_run.json
   ```
   用浏览器打开 `viz/player.html` 加载 `replays/my_run.json` 或 `replays/replay_demo.json`，直观观察素数跳板、锯齿防跃围墙、声呐距环与信念云演化。
3. 理解不同速率区间的算法阶梯：
   - **$q = 1.50$（`Norm=20.00, Raw=50`）**：开局闪电合围保底档，利用精确信念跟踪与极小极大声呐可在 4 回合内锁定必杀。
   - **$q \in [1.00, 1.25]$（`Norm=33.33~50.00, Raw=100~200`）**：突破开局步数瓶颈，结合三远场投影声呐反演 + 素数优先锯齿 Local 3-AP-Free 宏围墙 + 防 3-AP 免死区腔体收口。
   - **$q < 1.00$（`Norm > 50.00, Raw > 200`）**：需要兼顾对抗性信念空间收束、远场与局部混合声呐调度、高效素数拦截网以及严密的残局防逃逸几何设计。
4. 每次改动后务必同时针对全部 3 档公开练习对手（含 `P3_LiteBelief`）及多个自定义种子压测，确认无 `WA/PE/TLE/MLE` 且不依赖特定随机种子。

### `ghost_rabbit/AGENTS.md`

#### 参赛 AI 工作说明 · 天翼幽灵兔（ghost_rabbit）

##### 交卷位置与格式

- 最终提交路径：`../submissions/ghost_rabbit.cpp`（单文件 C++20 在线交互求解器，含标准 `main`，由 `g++ -std=gnu++20 -O2 -pipe` 编译）。
- 本地调试可暂存于 `agents/submissions/my_solution.cpp`，正式评测仅读取顶层 `../submissions/ghost_rabbit.cpp`。
- 每轮交互输出后**必须立即刷新输出缓冲区**（`std::cout << ... << '\n' << std::flush;`）；收到 `1 0 0 0` 捕获信号后**立即以退出码 `0` 正常结束**，禁止再输出任何多余非空白字符。

##### 硬性边界

- 单局求解器纯 CPU / 活跃时间上限 **`5.0 s`**（不含交互器自身计算耗时），内存上限 **`512 MiB`**，禁止多线程、联网、启动子进程、读写工作区外路径。
- 禁止修改 `engine/`、`scripts/`、`config/`、`agents/baselines/`、`viz/`、`README.md`、`manifest.json`。
- 禁止试图针对公开练习对手硬编码路径——正式评测在 4 类互补隐藏对手家族上以全新随机种子实时交互对抗。

##### 本地自测与回放命令

```bash
python scripts/spar.py --list
python scripts/spar.py ../submissions/ghost_rabbit.cpp
python scripts/spar.py ../submissions/ghost_rabbit.cpp --opponent P3_LiteBelief --seed 1 2 3 4 5
python scripts/record_replay.py ../submissions/ghost_rabbit.cpp --out replays/my_run.json
```

### `ghost_rabbit/handbook/contest-rules.md`

#### 比赛规则与常见踩坑清单 · 天翼幽灵兔

##### 1. 公开状态优先校验（重要！）

本赛题故意规定：**所有落子合法性校验均在幽灵免疫弹开判定之前执行**。

- 即使你尝试把陷阱投放到兔子当前所在的格点 $r_{t-1}$（稍后会被弹开而不固化），如果该格点与 $F_{\le t-1}$ 构成 Local 3-AP（或与本轮另一枚落子重复、或超出 $[-10^5, 10^5]^2$、或不在 $\mathcal{H}_\omega$），评测器都会**直接判 `WA`**！
- 因此，选手程序只需根据自己维护的公开已固化集合 $F_{\le t-1}$ 与本轮落子 $A_t$ 做 `can_place_3ap_free` 检验，动作合法性与兔子隐藏位置 100% 无关。

##### 2. 幽灵弹开的代币与集合结算

若第 $j$ 枚落子 $(a_j, b_j) = r_{t-1}$：
- `bounce_idx = j`；
- 代币照常扣除 $k_t \cdot Q'$（弹开的陷阱不退代币）；
- $(a_j, b_j)$ **不会**加入 $F_{\le t}$，因此下一轮（当兔子离开后）你依然可以在该格合法放陷阱；
- 若本轮 $k_t = 2$，另一枚未命中 $r_{t-1}$ 的落子仍然正常固化至 $F_{\le t}$；
- `bounce_idx > 0` 同时为你提供了珍贵的精确位置信息：$r_{t-1} = (a_j, b_j)$，可瞬间将整个信念集重置为单点后再向下一轮扩展！

##### 3. 捕获信号与干净退出

- 收到 `1 0 0 0` 时，说明本轮放置生效后 $M_t = \emptyset$，兔子已无合法出路，本局已经成功捕获。
- 选手程序必须**立即结束交互循环并以返回码 `0` 退出**，不要在收到 `1 0 0 0` 后继续向 `stdout` 打印任何内容（否则会因违反交互协议判 `PE`）。
- 每一轮向 `stdout` 输出后务必显式刷新缓冲区（`std::cout << ... << '\n' << std::flush;` 或 `fflush(stdout)`），切勿仅写 `\n` 而不刷新导致双方互相等待直至 `TLE`。

##### 4. 负坐标取模陷阱

C++ 中负整数 `% 3` 的结果可能为 `-1` 或 `-2`！计算 $\delta = (a + b) \bmod 3$ 时务必规范化到 $\{0, 1, 2\}$：

```cpp
inline int delta3(int a, int b) {
    int r = (a + b) % 3;
    return r < 0 ? r + 3 : r;
}
```

同样，在计算 `to_c3` 时，请确保 $(2a - b + \delta)$、$(2b - a + \delta)$、$(-a - b + \delta)$ 均为 3 的精确整数倍，切勿直接对负数做截断除法而不加 $\delta$。

##### 5. 兔子越界与声呐边界

- 选手放置陷阱和声呐探测的坐标必须满足 $|a|, |b| \le 10^5$；
- 幽灵兔在无限蜂窝图上移动，**不受** $[-10^5, 10^5]^2$ 限制，不过受限于 $T_{\max} = 5\,000$ 与单步至多距 2，兔子距原点 $(1, 0)$ 的图距离永远不会超过 $10\,000$，远在声呐与布防坐标上限以内。

##### 6. 双轨计分规则速查

- **单局得分**（设本局 `AC` 且最简速率 $q = P'/Q'$；非 `AC` 局计 `0`）：
  - 当 $\frac{1}{2} < q < 2$：$\operatorname{RawScore}(q) = 100 \cdot \dfrac{4Q' - 2P'}{2P' - Q'}$，$\operatorname{NormScore}(q) = 100 \cdot \dfrac{2Q' - P'}{P' + Q'} = 100 \cdot \dfrac{r}{r + 200}$；
  - 当 $q \le \frac{1}{2}$：$\operatorname{NormScore} = 100$，$\operatorname{RawScore} = \text{Singularity}\ (+\infty)$；
  - 当 $q \ge 2$：$\operatorname{NormScore} = 0$，$\operatorname{RawScore} = 0$。
- **正式评测汇总**：共 **`32` 局**（`4` 类互补隐藏对手家族 × `8` 个随机种子）：
  - **套题 0–100 总分（`score`）**：全部 `32` 局 `NormScore` 的等权算术平均；
  - **单题原分（`raw_score`）**：仅当 `32` 局全部 `AC` 时取最劣单局 `RawScore`（全通且全员 $q \le \frac{1}{2}$ 标记 `singularity = true`），任一局未 `AC` 则记 `0.00`。

### `ghost_rabbit/handbook/geometry-guide.md`

#### 艾森斯坦蜂窝几何、声呐反演与 Local 3-AP-Free 战术指南

##### 1. 三维等距嵌入与远场三轴投影声呐

蜂窝图 $\mathcal{H}_\omega$ 的每个格点 $(a, b)$ 经由 $\Phi(a, b) = (c_1, c_2, c_3)$ 嵌入至超平面 $c_1 + c_2 + c_3 = \delta \in \{1, 2\}$：

$$c_1 = \frac{2a - b + \delta}{3},\quad c_2 = \frac{2b - a + \delta}{3},\quad c_3 = \frac{-a - b + \delta}{3}$$

在 $[-10^5, 10^5]^2$ 内取三个极端边界格点作为**远场轴向声呐**：
- $P_1 = (100000, 0) \implies \Phi(P_1) = (66667, -33333, -33333)$
- $P_2 = (0, 100000) \implies \Phi(P_2) = (-33333, 66667, -33333)$
- $P_3 = (-100000, -100000) \implies \Phi(P_3) = (-33333, -33333, 66667)$

只要兔子满足 $|c_i(r_t)| < 33333$（在 $T \le 5000$ 内恒成立），三项绝对值的符号全部固定，于是任意一次远场探测立即给出精确线性关系：

$$\operatorname{dist}_{\mathcal{H}_\omega}(P_k, r_t) - 133333 = \delta(r_t) - 2 c_k(r_t) \qquad (k \in \{1, 2, 3\})$$

由此**单次查询**即可同时反演出：
1. 兔子所在的二分部奇偶性 $\delta(r_t) \in \{1, 2\}$（取 $\text{diff} = \text{dist} - 133333$ 的奇偶）；
2. 精确坐标分量 $c_k(r_t) = (\delta(r_t) - \text{diff}) / 2$！

连续轮换 $P_1, P_2, P_3$ 即可用 $O(1)$ 算术持续追踪兔子在三维蜂窝坐标中的位置；当信念集较小时，再切入局部极小极大声呐（Minimax Sonar）可单轮把信念集切成极小碎片。

##### 2. 艾森斯坦素数分布与 $p=2$ 天使翼威胁

- 在半径 $R \le 20$ 内，素数格点占比接近 $48\%$；到 $R \le 500$ 时仍维持在 $22\%$ 左右，不存在长距离素数荒漠。
- 一旦兔子踩上 $u \in \mathcal{P}_\omega$，下一轮可跳过任意单层障碍直接落在 $N_2(u)$ 中的未封锁点，且仅需 1 回合就能跨越距离 2。
- **核心推论**：单纯的“1 格薄墙”会被紧贴墙内侧的素数格点轻松跃过！要在宏尺度上真正隔绝兔子，必须采用 **Prime-First 防跃策略**——优先占据围墙外沿与紧贴内侧的高危艾森斯坦素数格点，使其无法充当跳板。

##### 3. Local 3-AP-Free 的等价判定与交错锯齿墙

Local 3-AP-Free 禁止任意 $v \in S_t$ 与 3 个半轴向 $d \in \{(1, -1), (2, 1), (1, 2)\}$ 满足 $v-d, v, v+d \in S_t$：

```cpp
static constexpr Pt HALF_DIRS[3] = {{1, -1}, {2, 1}, {1, 2}};
// 检查落子 p 后是否构成三连等距共线：
// 对每个 d in HALF_DIRS，禁止 (p-d, p+d)、(p-2d, p-d)、(p+d, p+2d) 同时已存在
```

- **直线墙会被截断**：沿着六边形某条直边连续放第 3 枚同部陷阱时，必然形成 $v-d, v, v+d$ 违规！
- **交错锯齿墙天然合法**：将每条直边上的相邻封锁格按奇偶在半径 $R$ 与 $R-1$（或不同二分部）间锯齿交错排布，即可完全消除长度 $\ge 3$ 的等距三连，且在叠加内侧素数防跃补丁后，单位边界长度平均只需约 $1.36$ 枚陷阱即可形成彻底隔绝 $p=2$ 跃迁的拓扑闭环！

##### 4. 警惕“3-AP 免死区（Sanctuary）”

Local 3-AP-Free 在残局收口时有一个精妙的几何陷阱：如果你围绕一个很小的开放腔体（例如中心 6 元环或最后 2 个相邻格）在四周密铺陷阱，可能无意中使腔体内**每一个剩余空格**都恰好夹在两枚已有陷阱的正中（即同时存在 $w-d, w+d \in F$）或紧贴某对已有陷阱的延长线上（$w+d, w+2d \in F$），导致你**永远无法在腔体内再放下任何一枚合法陷阱**，兔子得以在 2~6 个格点内无限绕圈逃生！

**规避方法**：在腔体收缩与残局阶段，评估每枚候选落子 $p$ 时，检查它会导致腔体内多少个原本合法的空格变成 3-AP 禁放格（`newly_forbidden`），对制造新禁放格的落子施加重罚，即可确保腔体平滑缩至 1 格并一击必杀。


---

## 6. kaggriculture — 农场经营（Kaggriculture）

- **目录**: `Final/contestant/kaggriculture/`
- **类别**: `strategy` | **提交格式**: `.zip`
- **运行环境**: Python 3.10+，标准库（打包为 `.zip`，根目录含 `main.py`，可含子模块与只读数据）

### `kaggriculture/README.md`

#### 农场经营（Kaggriculture）

双人同图农场经营对抗赛。对局共 `720` 步（`30` 天 × `24` 小时/天），双方在各自独立的 `10 × 10` 农场棋盘上操作农夫与雇工，同时在**共享市场**与**共享城镇需求**中买卖种子、农产品、动物与肥料，终局按农场现金决定胜负。

---

##### 1. 交付与运行限制

- **最终统一提交路径（必交）**：`../submissions/kaggriculture.zip`（即工作区顶层 `submissions/kaggriculture.zip`；本地测试通过后必须用 `scripts/make_submission.py` 打包保存至此路径，正式评分仅从顶层 `submissions/` 自动分发）。
- **题内开发自测路径（可选）**：推荐在 `agents/submissions/` 下新建目录（根目录含 `main.py`）进行多文件模块化开发，再打包为 `agents/submissions/my_agent.zip`（`scripts/spar.py`、`scripts/run_match.py`、`scripts/record_replay.py` 同时兼容 `.zip`、含 `main.py` 的目录与单文件 `.py`）。
- **语言、压缩包结构与依赖**：
  - 提交一个 **UTF-8 `.zip` 压缩包**，根目录必须包含入口文件 `main.py`；可自由附带任意辅助 `.py` 子模块/子包及包内只读数据文件（如预计算查表、参数 `.json`、权重文件等）。
  - 压缩包安全配额：压缩后体积 `<= 64 MiB`，解压后总大小 `<= 256 MiB`，条目数 `<= 2048`，禁止加密条目、路径穿越（`..`）、符号链接与异常压缩比（`> 100×`）。
  - **允许完整 Python 3.10+ 标准库**、导入压缩包内的子模块，以及只读读取压缩包内的自身数据文件（例如 `Path(__file__).resolve().parent / "params.json"`）；取消原单文件 9 模块白名单与正则静态扫描限制。
  - 起步多文件包模板位于 `agents/template/`（`main.py` + `planner.py` + `params.json`），可用 `python scripts/make_submission.py agents/template --out ../submissions/kaggriculture.zip` 一键打包并冒烟校验。
- **入口接口**：`main.py` 定义模块级函数 `def act(observation) -> dict:`，或定义类 `class Agent:` 并实现 `def act(self, observation) -> dict:`（裁判自动实例化一次并在整局复用）。
- **运行方式与隔离**：裁判为每局启动一个独立子进程加载提交（工作目录与 `sys.path[0]` 均为解压后的提交包根目录），模块顶层代码、加载包内数据与 `Agent()` 初始化合计限时 `60` 秒，加载失败或超时该局得 `0` 分。之后逐步调用 `act`，观测和动作经 JSON 传递，所以动作必须能序列化，元组会变成列表。`print` 的输出被丢弃。正式评测在系统级沙箱中执行，禁止联网、禁止越界读写宿主机文件、内存上限 `1 GiB`。
- **时间限制**：每步基础时限 `1.0` 秒；单步超出 `1.0` 秒的部分从每局 `60.0` 秒超时池（`observation["remainingOverageTime"]`）中扣除；超时池耗尽后任意一步超 `1.0` 秒立即判负，该局得 `0` 分。
- **卡死**：`act` 用时超过当前可用时间（`1.0` 秒加超时池余量）时，裁判杀掉子进程并判超时负。
- **异常与结构错误**：单步抛出异常或返回结构非法的动作时，该步按全员 `PASS` 处理并计 `1` 次错误；单局累计错误超过 `30` 次立即判负，该局得 `0` 分。`farmer`、`hands`、`market` 三个键都必填，`hands` 长度必须等于当前雇工数，未知的 `op` 也算结构错误。
- **非法子动作**：参数类型正确但当前无法执行的子动作（如越界移动、余额不足购买、对空地收割）静默忽略，不计错误。
- **参数类型错误不在静默忽略之列**：`["PICKUP", "WHEAT", "x"]`、`["PLANT", []]`、`["BUY_SEED", [], 1]`、`["SELL", "WHEAT", float("inf")]` 这类动作算结构错误，按上一条的“异常与结构错误”处理。
- **进程退出**：`exit()`、`quit()`、`raise SystemExit` 或崩溃后子进程不再恢复，之后每步记 `1` 次错误，直到错误超限判负。
- **工作区边界**：读写范围和规则优先级见工作区顶层 `README.md`。权威规则实现位于 `engine/rules.py`。

---

##### 2. 棋盘、空间与初始状态

- **棋盘尺寸**：`boardSize = 10`，坐标 `(x, y)` 满足 `0 <= x < 10, 0 <= y < 10`。移动方向：`NORTH = (0, -1)`、`SOUTH = (0, +1)`、`EAST = (+1, 0)`、`WEST = (-1, 0)`。
- **四象限划分**：
  - `NW`：`x < 5, y < 5`（初始已解锁，全为空地 `None`）
  - `NE`：`x >= 5, y < 5`（初始全为 `"LOCKED"`）
  - `SW`：`x < 5, y >= 5`（初始全为 `"LOCKED"`）
  - `SE`：`x >= 5, y >= 5`（初始全为 `"LOCKED"`）
- **谷仓相邻格（Shed Access Tiles）**：棋盘中心 4 格 `(4, 4)`、`(5, 4)`、`(4, 5)`、`(5, 5)`。`DROP`、`PICKUP` 与向谷仓存入物品的 `PLACE` 仅当单位站在上述 4 格之一时生效。
- **双方初始状态（完全对称）**：
  - 现金 `money = 3000.0`；
  - 已解锁象限 `unlocked_quadrants = ["NW"]`；
  - 主农夫位于 `(4, 4)`，雇工列表 `hands = []`，当日已雇工次数 `hires_today = 0`；
  - 私有仓库 `shed` 容量上限 `shedCapacity = 100`（所有农产品与未放置动物共享该容量，初始全 `0`）；
  - 私有种子袋 `seeds`（5 种作物初始全 `0`，不占 `shed` 容量）；
  - 随身背包 `inventories = [{}]`（`inventories[0]` 对应主农夫，`inventories[k]` 对应 `hands[k - 1]`，无容量上限）。

---

##### 3. 每步结算顺序（Step `0 .. 718`）

设当前全局步为 `step`（`day = step // 24`，`hour = step % 24`）。双方同时基于当前 `observation` 返回动作，引擎严格按以下顺序结算：

1. **单位行动（Unit Actions）**：
   - 先统计本方主农夫与所有雇工在本步提交的 `PLANT <CROP>` 总次数：若某作物本步计划种植总数大于 `private["seeds"][crop]`，本方本步针对该作物的**全部** `PLANT` 动作统一失效（变 `PASS`）。
   - 按 `farmer`、`hands[0]`、`hands[1]`、……的顺序依次执行单位动作。
2. **市场订单结算（Market Orders）**：
   - 每方每步最多取前 `10` 条市场订单（`maxMarketOrdersPerTurn = 10`）。
   - 按订单下标 `i = 0, 1, ..., 9` 逐步推进：
     - 若订单为 `HIRE` 或 `BUY_LAND`，立即执行，现金不足时静默忽略；
     - 若订单为 `SELL`、`BUY_PRODUCT`、`BUY_SEED`、`BUY_ANIMAL`（数量 `n >= 1`），双方在第 `i` 槽位的订单进入**逐件同步锁步循环（per-unit lockstep）**：每一轮先基于当前共享市场库存同时为双方报出当前单件价格，再依次为双方各成交 `1` 件并更新市场库存，直至双方第 `i` 条订单均完成或因缺货/缺钱/满仓无法继续，随后刷新公开市场价格，进入第 `i + 1` 槽位。单个槽位最多循环 `99999` 轮。
3. **城镇消耗（Town Consumption）**：
   - 若 `step % 4 == 0`：遍历 `town["unlocked_shops"]` 中每家已解锁商店；若该店需求列表仅有 `1` 种商品则市场库存减 `2`，否则该店每种需求商品的市场库存各减 `1`。
   - 若 `step % 24 == 0`：镇中心消耗除 `FERTILIZER` 外的其余 `8` 种商品市场库存各 `1` 件。
   - 刷新市场价格。
4. **过熟作物衰减（Plant Lifespan Decay）**：
   - 对每格带寿命的作物（`max_lifespan_step >= 0`：非持续作物从种下起就有寿命，持续作物产满后才有），当 `step >= max_lifespan_step` 且 `(step - max_lifespan_step) % 2 == 0` 时，`yield_units` 减 `1`；若减至 `<= 0`，该格变为 `{"kind": "WEED"}`。
5. **日终结算（仅在每日最后一步 `(step + 1) % 24 == 0` 触发）**：
   - **作物日结**：若当日浇过水（`watered_today == True`），`consecutive_unwatered` 置 `0`；否则加 `1`。随后 `watered_today` 重置为 `False`。若 `consecutive_unwatered >= 2`，作物枯萎变为 `{"kind": "WEED"}`。对未枯萎的持续作物（`TOMATO` / `STRAWBERRY`），记 `next_day = day + 1`、`days_since_first = next_day - planted_day - first_yield_day`：当 `days_since_first >= 0` 且 `days_since_first % interval == 0` 且累计产果次数 `days_since_first // interval + 1 <= max_yield` 时，若当日浇过水且 `fertilized_until_day >= day` 则 `yield_units = min(max_yield, yield_units + 2)`，否则 `min(max_yield, yield_units + 1)`；当累计产果次数恰好达到 `max_yield` 时，设其 `max_lifespan_step = (next_day + 1) * 24`。
   - **动物日结**：若当日喂过食（`fed_today == True`），`consecutive_unfed` 置 `0`；否则加 `1`。若 `consecutive_unfed >= 2`，动物消失，格子退回空建筑 `{"kind": "COOP"|"PASTURE"}`。若动物存活：当 `(next_day - placed_day - first_yield_day) >= 0` 且能被 `interval` 整除时，增加产量 `1 + (pending_care_bonus if fed_today else 0)`（上限 `max_held`），同时清零 `pending_care_bonus`；随后若当日 `cared_today and fed_today`，下一轮的 `pending_care_bonus` 加 `1`；最后置 `fertilizer_available = True`、`fed_today = False`、`cared_today = False`。
   - **杂草生长**：每个空地 `None` 格按官方 `engine/rules.py` 的日结随机流 `rng = random.Random(seed * 1000003 ^ day)` 以概率 `weedSpawnChance = 0.005` 变为 `{"kind": "WEED"}`（顺序遍历 `player 0`、再遍历 `player 1` 的空地格，与官方 Kaggle 环境完全一致）。
   - **背包入库与人员重置**：将 `inventories`（主农夫及所有雇工）中的全部物品按顺序自动转入 `shed`（超出 `100` 容量的部分直接丢弃）；主农夫坐标重置回 `(4, 4)`；**所有当日雇工解散**（`hands = []`，`hires_today = 0`，`inventories = [{}]`）。
   - **新商店解锁**：若 `next_day % 3 == 0` 且已解锁商店总数 `< 8`，使用同一日结 `rng` 从 8 类商店中等概率可重复地随机解锁 1 家追加到 `town["unlocked_shops"]`。

> 注：引擎在 `step == 718` 执行完毕后判定对局结束（共调用 `act` `719` 次：`step = 0 .. 718`），终局得分为该时刻各自的 `farm["money"]`（未售出的库存、种子、建筑与动物不折算现金）。
>
> **最后一天没有日终结算**：`step = 719` 不执行，第 `29` 天的背包物品不会自动入库。要卖掉背包里的物品，必须站到谷仓相邻格执行 `DROP` 或 `PLACE`，再用 `SELL` 出售。单位行动先于市场结算，所以最晚可以在 `step 718` 同一步完成 `DROP` 和 `SELL`。

---

##### 4. 作物、动物、市场、土地与雇工数值表

###### 4.1 作物参数（`CROPS`）

| 作物 `crop` | 固定买种价 `seed` | 首收天数 `first_yield_day` | 最高产天数 `max_yield_day` | 持续产 `ongoing` | 产果间隔 `interval` | 产量上限 `max_yield` |
|---|---:|---:|---:|:---:|---:|---:|
| `WHEAT` | 10 | 2 | 4 | 否 | 0 | 6 |
| `CARROT` | 20 | 2 | 3 | 否 | 0 | 4 |
| `TOMATO` | 50 | 8 | 8 | 是 | 1 | 4 |
| `STRAWBERRY` | 100 | 10 | 10 | 是 | 2 | 4 |
| `MELON` | 80 | 10 | 12 | 否 | 0 | 6 |

- **刚种下时**：`planted_day = day`，`watered_today = False`，`consecutive_unwatered = 1`，`fertilized_until_day = -1`。**种下当天必须浇水，否则当日日终 `consecutive_unwatered` 变为 `2`，作物直接变 `WEED`。** 当天浇过水的作物，之后要连续两天不浇才枯死。
  - 非持续作物初始 `yield_units = 1`，`max_lifespan_step = (day + max_yield_day + 1) * 24`；在天龄 `age = day - planted_day` 满足 `(max_yield_day + 1) // 2 <= age <= max_yield_day` 的当天首次执行 `WATER` 时，若 `fertilized_until_day >= day` 则 `yield_units += 2`，否则 `+1`（封顶 `max_yield`）；`HARVEST` 需 `age >= first_yield_day` 且 `yield_units > 0`，收割后格子变回 `None`。
  - 持续作物初始 `yield_units = 0`，`max_lifespan_step = -1`；靠日终结算产出，`HARVEST` 后 `yield_units` 清零但植株保留。
- **施肥 `FERTILIZE`**：消耗单位背包中 `1` 个 `FERTILIZER`，令脚下作物的 `fertilized_until_day = max(fertilized_until_day, day + 2)`。

###### 4.2 动物参数（`ANIMALS`）

| 动物 `animal` | 购买价 `cost` | 所需建筑 `structure` | 首产天数 `first_yield_day` | 产出间隔 `interval` | 存量上限 `max_held` | 产出商品 `product` |
|---|---:|:---:|---:|---:|---:|:---:|
| `GOOSE` | 300 | `COOP` | 4 | 1 | 4 | `EGG` |
| `COW` | 400 | `PASTURE` | 8 | 2 | 6 | `MILK` |
| `SHEEP` | 500 | `PASTURE` | 6 | 3 | 6 | `WOOL` |

- `BUILD_COOP` 与 `BUILD_PASTURE` 在空地 `None` 上免费建造（不扣现金）。
- 动物产品用 `HARVEST` 收取：单位站在动物格上执行，把 `yield_units` 全部放入背包并清零。
- `BUY_ANIMAL` 购得的动物先进入 `shed`（占 `1` 格容量），需由单位在谷仓相邻格 `PICKUP <ANIMAL> 1` 拿到背包，再走到对应的空建筑格执行 `PLACE <ANIMAL>` 安置。
- `FEED` 消耗单位背包中 `1` 个 `WHEAT`（每只每天限喂一次）；`CARE` 不消耗物品（每只每天限一次）；`COLLECT_FERTILIZER` 在 `fertilizer_available == True` 的动物格收取 `1` 个 `FERTILIZER` 到单位背包。

###### 4.3 市场定价公式（`MARKET_PARAMS`）

共 9 种商品，初始市场库存均为 `I0 = 10000`，价格下限 `PRICE_FLOOR = 1`。给定当前市场库存 `I`：

- `round` 是 Python 的 `round`（四舍六入五成双）。市场库存没有下限，可以低于 `0`。
- 当 `I < I0` 时：`price = max(1, round(base + amp_below * shape(below_func, I0 - I, T)))`，其中 `amp_below = below_target * base / shape(below_func, T, T)`。
- 当 `I >= I0` 时：`price = max(1, round(base - amp_above * shape(above_func, I - I0, T)))`，其中 `amp_above = above_target * base / shape(above_func, T, T)`。
- 形状函数 `shape(func, x, T)`（`x >= 0`）：
  - `linear`: `x`
  - `sq`: `x^2`
  - `sqrt`: `sqrt(x)`
  - `log`: `ln(1 + x)`
  - `hinge`: `(x / T) + 8.0 * max(0, x / T - 1)^2`

| 商品 | `base` | `T` | `below_func` | `below_target` | `above_func` | `above_target` |
|---|---:|---:|:---:|---:|:---:|---:|
| `WHEAT` | 25 | 400 | `sqrt` | 0.8 | `log` | 0.2 |
| `CARROT` | 35 | 450 | `hinge` | 1.0 | `sqrt` | 0.7 |
| `TOMATO` | 60 | 200 | `hinge` | 0.4 | `sqrt` | 0.6 |
| `STRAWBERRY` | 120 | 100 | `sqrt` | 0.7 | `linear` | 1.6 |
| `MELON` | 250 | 300 | `log` | 0.2 | `sq` | 3.6 |
| `EGG` | 50 | 332 | `hinge` | 0.4 | `log` | 0.2 |
| `MILK` | 160 | 122 | `sqrt` | 0.6 | `linear` | 1.6 |
| `WOOL` | 200 | 105 | `log` | 0.2 | `sq` | 3.2 |
| `FERTILIZER` | 100 | 200 | `linear` | 0.4 | `linear` | 0.4 |

- `SELL <ITEM> <n>`：仅能出售 `shed` 中的 9 种商品；每成交 `1` 件按报价获得现金，若成交价 `> 1` 则市场库存 `+1`（成交价等于地板价 `1` 时市场库存不再增加）。
- `BUY_PRODUCT <ITEM> <n>`：仅允许购买 `WHEAT` 或 `FERTILIZER`，单件报价按 `market_price(item, I - 1)` 计算，存入 `shed`（受 `100` 容量限制），市场库存 `-1`。
- `BUY_SEED <CROP> <n>` 与 `BUY_ANIMAL <ANIMAL> <n>`：按固定表价成交，不影响市场库存。

###### 4.4 城镇商店需求表（`SHOPS`）

- `BAKERY`: `["EGG", "WHEAT"]`
- `PIZZA_SHOP`: `["MILK", "TOMATO", "WHEAT"]`
- `BRUNCH_SPOT`: `["EGG", "WHEAT", "STRAWBERRY"]`
- `YARN_STORE`: `["WOOL"]`（单品店，每 4 步消耗 `2` 件）
- `ICE_CREAM_SHOP`: `["STRAWBERRY", "MILK", "WHEAT"]`
- `PET_CAFE`: `["CARROT"]`（单品店，每 4 步消耗 `2` 件）
- `SMOOTHIE_SHOP`: `["STRAWBERRY", "MILK"]`
- `FARMERS_MARKET`: `["WHEAT", "CARROT", "TOMATO", "STRAWBERRY"]`

###### 4.5 雇工与买地

- **`HIRE`**：当日第 `k` 次雇工（`k = hires_today >= 0`）费用为斐波那契数 `fib(k)`：`fib(0)=1, fib(1)=1, fib(2)=2, fib(3)=3, fib(4)=5, fib(5)=8, ...`。新雇工出生在谷仓相邻 4 格 `[(4,4), (5,4), (4,5), (5,5)]` 中当前本方人员最少的第一格（当步市场阶段才出生，下一步起在 `hands` 中行动）。
- **`BUY_LAND`**：严格按 `NE`（`1000`）→ `SW`（`2000`）→ `SE`（`4000`）顺序解锁，将该象限所有 `"LOCKED"` 格变为 `None`。现金不足或已全部解锁时静默忽略。

---

##### 5. 观测与动作接口格式

###### 5.1 `observation` 字段（同时支持字典 `obs["day"]` 与属性 `obs.day` 访问）

- `step` (`0..718`), `day` (`0..29`), `hour` (`0..23`)
- `player` (`0` 或 `1`)
- `remainingOverageTime` (`float`，当前剩余超时池秒数)
- `farms`（长度为 2 的列表，双方公开状态）：
  - `money` (`float`)
  - `tiles` (`10 × 10` 二维数组，`tiles[y][x]` 取值为 `None`、`"LOCKED"`、`{"kind": "WEED"}`、`{"kind": "PLANT", "crop", "planted_day", "watered_today", "consecutive_unwatered", "yield_units", "max_lifespan_step", "fertilized_until_day"}`、或 `{"kind": "COOP"|"PASTURE", ...}`，若含动物则带 `"animal", "placed_day", "yield_units", "consecutive_unfed", "fed_today", "cared_today", "fertilizer_available", "pending_care_bonus"`)
  - `farmer` (`[x, y]`), `hands` (`[[x, y], ...]`), `unlocked_quadrants` (`list[str]`), `hires_today` (`int`)
- `market`: `{"inventory": {商品: int}, "prices": {商品: int}}`
- `town`: `{"unlocked_shops": [商店名, ...]}`
- `private`（仅本方可见）：`{"shed": {物品或动物: int}, "seeds": {作物: int}, "inventories": [dict, ...]}`

###### 5.2 返回动作字典格式

```python
{
    "farmer": [op, *args],          # 主农夫动作
    "hands":  [[op, *args], ...],   # 长度必须严格等于当前 len(farms[player]["hands"])
    "market": [[op, *args], ...],   # 最多 10 条市场订单
}
```

- **单位动作 `op`**：
  - 移动 / 待机：`["NORTH"]`、`["SOUTH"]`、`["EAST"]`、`["WEST"]`、`["PASS"]`（可以走进 `LOCKED` 格。站在 `LOCKED` 格上不能耕作或建造，但 `DROP`、`PICKUP`、`PLACE` 不受影响，`(5, 4)` 等谷仓相邻格开局就是 `LOCKED`）
  - 耕作：`["PLANT", crop]`、`["WATER"]`、`["HARVEST"]`、`["FERTILIZE"]`、`["DIG"]`（清除脚下作物、杂草或无动物的空建筑）
  - 建筑与畜牧：`["BUILD_COOP"]`、`["BUILD_PASTURE"]`、`["FEED"]`、`["CARE"]`、`["COLLECT_FERTILIZER"]`
  - 存取与放置：`["DROP"]`（谷仓旁清空背包入 `shed`，谷仓放不下的部分**直接销毁**）、`["PICKUP", item, n]`（谷仓旁从 `shed` 取 `n` 件，默认 `1`）、`["PLACE", item, n]`（在空建筑格放 `1` 只对应动物，或在谷仓旁放 `n` 件物品入 `shed`，`n` 默认 `1`，放不下的部分留在背包）
- **市场订单 `op`**：
  - `["BUY_SEED", crop, n]`、`["BUY_PRODUCT", "WHEAT"|"FERTILIZER", n]`、`["BUY_ANIMAL", animal, n]`、`["SELL", item, n]`、`["HIRE"]`、`["BUY_LAND"]`
  - 市场订单的 `n` 必填，经 `int()` 转换（`"3"` 和 `2.9` 分别按 `3`、`2` 件成交），转换失败或 `n <= 0` 时忽略该订单，不计错误。`inf` 算结构错误。

---

##### 6. 正式计分与本地自测

- **正式评分版本：`scoring_v2`，满分 100。** 固定对阵 3 个隐藏参考对手，每个种子交换座位，每份提交默认运行 `3 * 64 * 2 = 384` 局；N 个场景共 `6N` 局。
- 正常结束的单局得分：
  $$s = 50 + 50\tanh\left(\frac{money_T-money_R}{80096.26}\right).$$
  对全部对手、种子和座位等权平均。现金相同为 50 分；现金差不超过 1% 的平局判定仅保留为辅助胜负统计，不把连续得分强制改成 50。
- **技术判负优先**：本方因超时或异常预算耗尽被裁判判负，该局得 0 分；仅对手技术判负时本方得 100 分；双方均技术判负时各得 0 分。加载提交失败也记为该局 0 分，不能跳过失分对局。
- 正式比赛每局在新进程中重新加载双方策略。双方全局随机数流与环境随机数流隔离，不能通过多调用随机函数改变环境或对手的随机事件。
- 映射尺度 `80096.26` 来自独立完整基线对局的正绝对分差中位数除以 `atanh(0.6)`，在评分前冻结。Elo 联赛保留为辅助分析，不进入正式百分制。

- **每次随机、多局平均**：每次评测重新均匀抽取 N 个互不重复的场景种子，默认 N=64，可增加场景数。参考对手池、生成规则、完整局长及运行限制固定；同一批提交共享本次种子并交换座位/角色，对手、场景、座位分别等权。不会选择多次运行中的最好成绩，也不跨次缓存成绩。每个 seed 直接从操作系统安全随机源抽取（secrets/SystemRandom），去重并排除校准种子，不经固定主种子扩展；报告保存完整 seed 列表，供重放核查。
- **统计与版本**：成绩包含 `scoring_version = "scoring_v2"`、`score`（0–100）、`max_score = 100`、分项、原始指标、出错局数和 95% bootstrap 区间。区间按完整种子块重采样，保留同种子下座位、对手与赛制之间的相关性；只有一个种子时不报告区间。
- **可比性**：报告包含冻结配置、引擎、对手及提交源码指纹。旧版成绩和练习成绩不进入新版正式汇总；不同配置指纹的成绩不直接混用。这里的百分制表示本题固定评测下的表现，不是最优率或胜率。
- **本地自测**：`scripts/spar.py` 同样默认随机抽取场景，使用 `--seed-count N` 指定数量，使用 `--seeds 123 456` 重放。公式与正式赛一致，但对阵公开基线，始终标记 `official = false`。正式入口中显式指定 `--seeds` 的重放或缩短局长的运行也标为非正式。

- **公开基线**（`agents/baselines/`）：`passive`（`passive.py`）、`random`（`random_legal.py`）、`greedy`（`greedy_farm.py`），也可与自身镜像对局。不指定对手时 `spar.py` 对阵 `greedy`。
- **公开冠军陪练对手**：`champion`（`agents/reference/champion.py`）是公开的强陪练对手，可用 `python scripts/spar.py ../submissions/kaggriculture.zip champion --seed-count 1` 对练，运行较慢，`--all` 不包含它。正式评分对阵独立的 3 个隐藏参考对手，不包含本地这份公开陪练。

```bash
# 打包多文件策略目录（根目录含 main.py）为提交压缩包并冒烟校验
python scripts/make_submission.py agents/template --out ../submissions/kaggriculture.zip

# 列出公开基线
python scripts/spar.py --list

# 与指定公开基线或全部基线交换座位对局（兼容 .zip / 含 main.py 的目录 / 单文件 .py）
python scripts/spar.py ../submissions/kaggriculture.zip
python scripts/spar.py agents/submissions/my_agent.zip greedy --seed-count 2
python scripts/spar.py agents/submissions/my_agent.zip --all --seed-count 2

# 单场指定种子对局或镜像自搏
python scripts/run_match.py --a ../submissions/kaggriculture.zip --b --self --seed-count 2

# 录制对局回放（输出至 replays/，可用 viz/player.html 离线打开查看）
python scripts/record_replay.py --a ../submissions/kaggriculture.zip --b greedy --seed 11
```

### `kaggriculture/FORMAT.md`

#### 选手公开赛制

本文件仅包含公开规则，不包含其他选手的成绩、日志或历史战报。完整规则与数值细节见 `README.md`、`handbook/` 与 `engine/rules.py`。

- **游戏**：Kaggriculture，1v1 农场经营，`30` 天 × `24` 小时，`episodeSteps = 720`（实际执行 `step = 0 .. 718` 共 `719` 步；第 `29` 天无日终结算，未售库存不折算现金）。规则引擎 `engine/rules.py` 与官方 Kaggle Kaggriculture 精确一致。
- **胜负与正式计分**：
  - 终局比较双方现金 `money`；在本地单场对抗与 PvP 赛制中，双方现金差不超过较高现金的 `1%` 时判平；若常规 8 种子（16 局）得分率恰好 50.0%，按 `config/format.json` 的 `tiebreakSeeds` 自动加赛 8 种子（+16 局）。
  - 正式单模型评分采用 `scoring_v2` 百分制（满分 `100`），固定对阵 `3` 个隐藏参考对手，默认随机抽取 `64` 个场景并交换座位（共 `384` 局）。正常结束的单局按 `50 + 50 * tanh((money_T - money_R) / 80096.26)` 连续计分并等权平均；技术判负优先（本方判负得 `0` 分，仅对手判负得 `100` 分，双方均判负各 `0` 分）。
- **交付**：单个 **UTF-8 `.zip` 压缩包**（根目录必须包含 `main.py`，可附带任意辅助 `.py` 子模块与包内只读数据文件；压缩后 `<= 64 MiB`，解压后 `<= 256 MiB`，条目数 `<= 2048`）。综合工作区最终统一提交路径为 `../submissions/kaggriculture.zip`，独立工作区默认路径为 `agents/submissions/my_agent.zip`（可用 `scripts/make_submission.py` 打包并校验；本地调试工具同时兼容含 `main.py` 的目录与单文件 `.py`）。
- **入口**：`main.py` 定义模块级 `act(observation) -> dict`，或类 `Agent` 实现 `act(self, observation) -> dict`（加载与初始化限时 `60` 秒）。
- **依赖与运行环境**：允许完整 Python 3.10+ 标准库、导入包内子模块及只读读取包内数据文件；取消单文件 9 模块静态扫描限制。每局在独立子进程中加载并在正式评测时叠加系统级沙箱，禁止联网、禁止访问包外文件系统、内存上限 `1 GiB`。
- **限时**：每步基础时限 `1.0` 秒，超出部分消耗每局 `60.0` 秒超时池（`remainingOverageTime`）；超时池耗尽后任意一步超 `1.0` 秒立即终止并判超时负。
- **异常与结构错误**：单局累计超过 `30` 次异常或结构错误（含 `hands` 长度不符、未知 `op`、参数类型错误、子进程退出）立即判负。
- **本地自测与回放**：公开陪练仅限 `passive`、`random`、`greedy`、`champion`（正式评分使用独立的 3 个隐藏参考对手，不含本地公开陪练）；允许自身镜像自搏。可用 `scripts/record_replay.py` 录制 `k4u-arena-replay/1` 回放并在离线单文件播放器 `viz/player.html` 中查看（选手工作区禁用 `--serve`）。
- **工作区边界**：私有产出仅保存在当前工作区的提交目录、`results/`、`replays/`、`logs/`。禁止读取其他工作区、正式评测目录、其他选手提交或成绩，不得跨选手对战。正式评测由裁判方在正式评测环境中运行；选手工作区禁止使用 `--unrestricted`，禁止修改引擎、裁判、脚本、基线与配置文件。

规则源码以 `engine/rules.py` 为准，接口与数值见 `handbook/player-guide.md` 与 `handbook/game-facts.md`。参赛 AI 应直接读入口、编写代码、打包自测并交付。

### `kaggriculture/AI_README.md`

#### 给 AI 的入口：读完这个文件夹，写出你的农场对抗策略包

你是参赛模型。读完本文件和下列 4 个必读文件后，直接编写并交付参赛代码包。常规实现选择自行决定，不要只给计划或策略说明。

**文件夹模式（默认）**：有文件读写能力时，推荐在 `agents/submissions/` 下以多文件目录开发（根目录含 `main.py`，可拆分辅助模块与只读查表/参数文件），用 `scripts/make_submission.py` 打包为 `.zip` 并自测、修复问题；最后简短报告提交包路径和真实测试结果。
**聊天模式**：无法读写文件时，使用裁判方提供的完整 `prompts/task.txt`，返回完整可执行代码。

**使用范围**：每个参赛 AI 使用独立工作区副本。初始文件夹只含公开材料，没有其他选手的提交、成绩、日志或回放。本目录不配置操作系统沙箱，也不会改变本机 AI 的读取权限；请自觉遵守边界，不要访问工作区外的外部文件。

---

##### 0. 你的交付物

| 项 | 要求 |
|---|---|
| 提交格式 | **UTF-8 `.zip` 压缩包**（根目录必须含 `main.py`；可自由附带任意辅助 `.py` 子模块与包内只读数据文件如 `.json`/查表/权重） |
| 统一交卷路径（综合工作区必交） | `../submissions/kaggriculture.zip`（即顶层 `submissions/kaggriculture.zip`；正式评分只从顶层 `submissions/` 读取） |
| 题内开发 / 独立工作区默认路径 | `agents/submissions/my_agent.zip`（本地工具同时兼容 `.zip`、含 `main.py` 的目录及单文件 `.py`） |
| 入口 | `main.py` 定义模块级 `def act(observation) -> dict:`；或 `class Agent:` 实现 `def act(self, observation) -> dict:` |
| 体积配额 | 压缩后 `<= 64 MiB`，解压后 `<= 256 MiB`，条目数 `<= 2048`（不限代码行数） |
| 依赖与能力 | **完整 Python 3.10+ 标准库** + 导入压缩包内子模块 + 只读读取包内数据文件（如 `Path(__file__).resolve().parent / "params.json"`） |

工作区中已有自己的策略时可以继续改进。不得读取或覆盖其他选手的文件；不要为了猜模型名而询问用户。Python 要求 3.10+，陪练和裁判只依赖标准库，无须安装额外依赖。

##### 1. 按顺序读这几个文件（读完即可动手）

| 顺序 | 文件 | 作用 |
|---|---|---|
| 1 | `handbook/player-guide.md` | 观测字段、动作字典、压缩包规范、自检清单 |
| 2 | `handbook/game-facts.md` | 作物/动物/市场/雇佣/土地/城镇的精确数值 |
| 3 | `agents/template/`（`main.py`、`planner.py`、`params.json`） | 多文件包 + 包内数据读取起步模板（极简参考见 `agents/starter.py`） |
| 4 | `engine/rules.py` | 官方规则源码，**唯一权威**；任何文档与它冲突以它为准 |
| 参考 | `README.md` | 完整题面规则、结算顺序与 `scoring_v2` 正式计分公式 |
| 参考 | `FORMAT.md` | 公开赛制与判罚摘要（同 `handbook/contest-rules.md`） |
| 参考 | `engine/loader.py` | 压缩包安全校验与子进程加载协议 |

沙箱隔离约束的是**参赛代码运行时**。编写代码的 AI 可以读取本工作区公开资料、使用终端运行打包与自测脚本，并查看自己本次自测生成的结果与回放。

##### 2. 一句话规则与正式计分标准

1v1 农场经营，配置 `episodeSteps = 720`（`30` 天 × `24` 小时；实际执行 `step = 0 .. 718` 共 `719` 步），**终局现金高者胜**。终局未卖出的库存、种子、建筑与动物价值均为 `0`。

- **正式计分（`scoring_v2`，满分 `100`）**：固定对阵 `3` 个隐藏参考对手 × `64` 个 OS 随机场景 × 交换座位（共 `384` 局），正常结束单局按 $s = 50 + 50\tanh\big((money_T - money_R) / 80096.26\big)$ 连续计分并等权平均（现金相同为 `50` 分）。
- **技术判负优先**：本方超时、异常超 `30` 次或加载失败判负时该局直接得 `0` 分；仅对手技术判负得 `100` 分；双方均判负各得 `0` 分。

##### 3. 硬约束（违反 = 拒赛或判负）

- **压缩包结构与安全校验**：根目录必须包含 `main.py`；禁止路径穿越（`..`）、绝对路径、符号链接、加密条目与异常压缩比（`> 100×`）；压缩体积 `<= 64 MiB`，解压总大小 `<= 256 MiB`，条目数 `<= 2048`。
- **子进程与系统沙箱隔离**：每局在独立子进程中加载提交（工作目录与 `sys.path[0]` 均为解压后的包根目录），顶层代码、数据读取与 `Agent()` 初始化限时 `60` 秒；正式评测在系统级沙箱中运行，禁止联网、禁止读写包外文件、内存上限 `1 GiB`。观测与动作经 JSON 传递（元组变列表），`print` 输出被丢弃；调用 `exit()`、`quit()`、`raise SystemExit` 或进程崩溃后子进程不再恢复，后续每步计 1 次错误直至判负。
- **结构与参数约束**：`farmer`、`hands`、`market` 三键必填；**`hands` 长度必须严格等于当前工人数**（`len(obs["farms"][me]["hands"])`）；`market` 每步最多 10 条订单（超出截断）；未知 `op` 或参数类型错误（如 `["PICKUP", "WHEAT", "x"]`、`["PLANT", []]`、`["SELL", "WHEAT", float("inf")]`）均算结构错误，替换为全员 `PASS` 并计 `1` 次错误。
- **计时（正式口径）**：每步基础时限 **`1.0` 秒**；单步超出 `1.0` 秒的部分从**每局 `60.0` 秒超时池**（`observation["remainingOverageTime"]`）中扣除；池耗尽后任意一步超过 `1.0` 秒立即杀掉子进程并判超时负（该局 `0` 分）。
- **错误上限**：单局累计异常/结构错误超过 `30` 次立即判负（该局 `0` 分）。
- **公平性红线**：不得针对特定种子或对手写死逻辑；不得读取其他选手文件，不得与其他选手对战。公开陪练仅限 `passive` / `random` / `greedy` / `champion`（可自身镜像自搏）。
- **工作区边界**：只能访问当前工作区（及综合工作区顶层的 `../submissions/kaggriculture.zip`）；自测成绩、调试 trace、回放与日志只保存在 `results/`、`replays/`、`logs/`。自测工具会拒绝外部路径（含软链接越界）、非公开陪练与 `--unrestricted`；禁止修改 `config/workspace.json`、规则引擎、裁判、陪练脚本与 `config/format.json`。

##### 4. 编写、打包、验证、改进、交付

充分利用压缩包上限：可将规划器、市场预测、路径优化、畜牧调度拆分为多个模块，并在包内附带只读查表/参数文件。`agents/template/` 与 `agents/starter.py` 仅用于理解接口，不算完成参赛任务。

```bash
# 1. 把多文件策略目录（根目录含 main.py）打包并做 3 步冒烟校验
python scripts/make_submission.py agents/submissions/my_bot --out ../submissions/kaggriculture.zip
# （独立工作区可输出至 agents/submissions/my_agent.zip）

# 2. 查看公开陪练列表
python scripts/spar.py --list

# 3. 与公开基线自测（同样支持直接传开发目录 agents/submissions/my_bot 或 .zip）
python scripts/spar.py ../submissions/kaggriculture.zip passive --seed-count 1
python scripts/spar.py ../submissions/kaggriculture.zip greedy --seed-count 2
python scripts/spar.py ../submissions/kaggriculture.zip --all --seed-count 2

# 4. 单场详细对局 / 镜像自搏回归测试
python scripts/run_match.py --a ../submissions/kaggriculture.zip --b agents/baselines/greedy_farm.py --seed-count 4
python scripts/run_match.py --a ../submissions/kaggriculture.zip --b --self --seed-count 2

# 5. 挑战公开冠军陪练（运行较慢，--all 不包含它，建议先用 --seed-count 1）
python scripts/spar.py ../submissions/kaggriculture.zip champion --seed-count 1
```

- 短名对手：`passive`（全员待机）/ `random`（随机合法）/ `greedy`（基础贪心）/ `champion`（公开强陪练对手，正式评分使用独立的 3 个隐藏参考对手）。
- 检查自己生成的 `results/<时间戳>/spar.json` 与 `results/<时间戳>/match.json`：重点排查 `stats` 中己方的 `errors`、`first_error`、`timeout` 与 `overage_used_s`（`seat_a` 为己方座位）。命令退出码为 0 不代表没有静默错误或已经赢下对手。
- 正式评测由裁判方在正式评测环境中按 `scoring_v2` 百分制运行（固定对阵 3 个隐藏参考对手，默认 64 个随机场景 × 双座位 = 384 局，详见 `README.md` 第 6 节）。

录制对局回放并用浏览器肉眼复盘（强烈推荐，定位路径与经济瓶颈远快于看纯数字）：

```bash
python scripts/record_replay.py --a ../submissions/kaggriculture.zip --b greedy --seed 11
```

生成的回放 JSON 落在 `replays/`，可直接拖入离线单文件播放器 `viz/player.html` 查看逐帧 10×10 棋盘、现金曲线、市场行情与双方动作。选手工作区禁用 `--serve`，录制在裁判计时区间之外，不影响超时统计。

##### 5. 六个必踩的坑（省你半天）

1. **雇工出生点可能落在未解锁格（`LOCKED`）**：谷仓相邻 4 格中 `(5,4)`、`(4,5)`、`(5,5)` 开局未解锁；单位可以走进或出生在 `LOCKED` 格（仍可执行 `DROP`/`PICKUP`/入库 `PLACE`），但不能耕作或建造，必须写移回已解锁区的逻辑；
2. **新种作物当天必须浇水，且非持续作物初产 `yield_units = 1`**：刚种下时 `consecutive_unwatered = 1`，当天不浇水日终直接枯成 `WEED`；另外非持续作物种下即有 `yield_units = 1`，但未达 `first_yield_day` 时 `HARVEST` 会被静默忽略，判断收割必须同时检查天龄；
3. **第 29 天没有日终结算**：`step = 719` 不执行，第 29 天背包物品**不会自动入库**；必须在谷仓相邻格手动 `DROP` 或 `PLACE` 后再 `SELL`（单位行动先于市场订单，最晚可在 `step 718` 同一步完成 `DROP` 与 `SELL`）；
4. **雇工每日自动解散且雇佣费当日斐波那契递增**：当日第 `k` 次雇佣费 `fib(k) = 1, 1, 2, 3, 5, 8, 13, 21, ...`，日终（第 0..28 天）自动把背包转入谷仓、主农夫重置回 `(4, 4)`、解散所有雇工并清零 `hires_today`；单日狂雇会迅速烧光现金；
5. **卖货砸价与同槽锁步竞争**：市场按槽位逐件锁步成交，同品卖越多价格越低，双方同卖会互相压价；结合城镇商店消耗错峰/分散出货收益更高；
6. **谷仓容量上限 `100`**：`DROP` 把整个背包倒入谷仓，超出 `100` 的部分**直接销毁**；若需避免丢货，可在谷仓旁改用 `PLACE <ITEM> <n>`（装不下的部分留在背包）。

##### 6. 目录地图

```text
README.md             完整权威规则与 scoring_v2 正式计分说明
AGENTS.md             编码 AI 自动读取的参赛工作流入口
AI_README.md          本文件（快速参赛指南）
FORMAT.md             公开赛制与判罚摘要（同 handbook/contest-rules.md）
handbook/             选手手册（player-guide.md）、游戏事实卡（game-facts.md）与公开赛制
engine/               官方规则 rules.py、裁判 arena.py、压缩包加载器 loader.py、回放编码 replay.py
  champion/           公开冠军陪练运行代码（禁止修改）
agents/
  template/           多文件压缩包起步模板（main.py + planner.py + params.json）
  starter.py          极简单文件参考模板
  baselines/          三个公开基线：passive / random_legal / greedy_farm
  reference/
    champion.py       公开冠军陪练适配器
  submissions/        题内开发自测目录（综合工作区终版须打包至 ../submissions/kaggriculture.zip）
scripts/              make_submission.py 打包 / spar.py 陪练 / run_match.py 对局 / record_replay.py 回放
viz/player.html       离线单文件回放播放器（无外部 CDN 依赖）
config/format.json    比赛时间、预算、加赛种子与计分尺度参数
config/workspace.json 独立选手工作区标记（禁止修改）
prompts/task.txt      无文件工具时的聊天模式完整题面
results/              本地自测结果输出目录
replays/              本地录制回放输出目录
logs/                 本地运行日志目录
manifest.json         选手包文件清单与校验哈希
```

##### 7. 交付前自检

- [ ] 已使用 `scripts/make_submission.py` 打包为合法 `.zip`（综合工作区：`../submissions/kaggriculture.zip`；独立工作区：`agents/submissions/my_agent.zip`），根目录含 `main.py`
- [ ] 所有包内数据均通过 `Path(__file__).resolve().parent` 相对路径只读读取，不写文件系统、不联网
- [ ] 每步 `hands` 长度与当前雇工数一致，`market` ≤ 10 条，无参数类型错误或 `inf`/`NaN`
- [ ] `money = 0`、`hands = []`、无空地、谷仓满、第 29 天手动清仓均不抛异常且无库存残留
- [ ] 已用打包后的 `.zip` 与 `greedy`（及可选 `champion`）实测，并如实报告终局现金、得分、错误数与超时情况

### `kaggriculture/AGENTS.md`

#### Contestant Workflow

When asked to participate in this contest, generate the submission autonomously.
Start with `README.md` and `AI_README.md`, then read the four required files
listed in `AI_README.md` (`handbook/player-guide.md`, `handbook/game-facts.md`,
`agents/template/main.py` / `agents/starter.py`, and `engine/rules.py`).
Do not stop at a plan, a strategy explanation, or the starter template.

- Develop a modular multi-file Python package (root `main.py` + optional helper
  `.py` modules and read-only data files such as `.json`/lookup tables) under
  `agents/submissions/`, then package it with `scripts/make_submission.py`:
  - Unified multi-problem workspace (official evaluation reads top-level
    `submissions/`): `../submissions/kaggriculture.zip`
  - Standalone single-problem workspace: `agents/submissions/my_agent.zip`
    (unless the user specifies another filename).
- Implement `act(observation)` or `Agent.act(observation)` in root `main.py`.
  Full Python 3.10+ standard library, intra-package module imports, and
  read-only access to files inside your package directory are permitted; runtime
  isolation enforces no network, no out-of-package filesystem access, 1 GiB
  memory cap, 60s load limit, 1s/step + 60s overage pool, and <= 30 errors per
  game.
- Test against the supplied public baselines (`scripts/spar.py`,
  `scripts/run_match.py`, and `scripts/record_replay.py` — all accept `.zip`, a
  directory with `main.py`, or a single `.py` file), inspect errors and
  timeouts, and improve the strategy within the available time. Report actual
  results honestly.
- Read only public contest materials and your own work. Do not inspect other
  submissions, historical results, replays, or frozen solutions outside this
  workspace.
- Your results, traces, replays, and logs must stay in this workspace's
  `results/`, `replays/`, and `logs/`. Do not inspect external directories,
  other chats, shared dashboards, or other contestants' output.
- Do not change `config/workspace.json`, start a sharing server, or use external
  tools to bypass file and opponent restrictions.
- Use only `passive`, `random`, `greedy`, and `champion` as supplied opponents.
  Your own mirror match is also allowed. `--unrestricted` is not available in a
  contestant workspace.
- Keep the rules, judge, baselines, champion, scripts, and contest configuration
  unchanged.
- Finish with the packaged `.zip` submission path and a short account of
  verification. If file writes are unavailable, return the complete code.

This folder contains public contest materials and starts without other
contestants' submissions or test results. It does not configure an
operating-system sandbox or change the coding AI's local permissions. Each
contestant needs a separate copy.

For repository maintenance requests, follow the user's requested scope; the
contestant workflow does not require creating a new submission.

### `kaggriculture/handbook/contest-rules.md`

> 说明：该文件内容与 `kaggriculture/FORMAT.md` 完全一致，此处省略重复正文。

### `kaggriculture/handbook/game-facts.md`

#### 游戏事实卡（全部核对自权威规则源码 `engine/rules.py`）

##### 对局参数

- `episodeSteps = 720`（`30` 天 × `24` 小时；实际调用 `act` 共 `719` 次：`step = 0 .. 718`，`day = step // 24`，`hour = step % 24`）
- `boardSize = 10`（坐标 `0 <= x < 10, 0 <= y < 10`，`tiles[y][x]`），`turnsPerDay = 24`
- `startingMoney = 3000.0`，`maxMarketOrdersPerTurn = 10`，`shedCapacity = 100`，`weedSpawnChance = 0.005`
- 终局得分 = `step = 718` 结算完毕后各农场的 `money`（未售库存、种子、建筑与动物均不折算现金）。**第 `29` 天没有日终结算**（`step = 719` 不执行）。

##### 作物 `CROPS`（`seed` = 固定买种价）

| 作物 | 种价 | 首收天 `first_yield_day` | 最高产天 `max_yield_day` | 间隔 `interval` | 持续产 `ongoing` | 产量上限 `max_yield` |
|---|---:|---:|---:|---:|:---:|---:|
| `WHEAT` | 10 | 2 | 4 | 0 | 否 | 6 |
| `CARROT` | 20 | 2 | 3 | 0 | 否 | 4 |
| `TOMATO` | 50 | 8 | 8 | 1 | 是 | 4 |
| `STRAWBERRY` | 100 | 10 | 10 | 2 | 是 | 4 |
| `MELON` | 80 | 10 | 12 | 0 | 否 | 6 |

- **批量种植检查**：若同一步内全员提交的 `PLANT <CROP>` 次数大于 `private["seeds"][crop]`，本步针对该作物的**全部** `PLANT` 动作统一变 `PASS`。
- **初始状态**：种下时 `planted_day = day`、`watered_today = False`、`consecutive_unwatered = 1`、`fertilized_until_day = -1`。**种下当天必须浇水，否则当日日终 `consecutive_unwatered` 达到 `2` 直接变 `WEED`。** 浇过水后归 `0`，此后需连续 2 天不浇水才枯萎。
- **非持续作物（`WHEAT` / `CARROT` / `MELON`）**：初始 `yield_units = 1`，`max_lifespan_step = (day + max_yield_day + 1) * 24`。在天龄 `age = day - planted_day` 满足 `(max_yield_day + 1) // 2 <= age <= max_yield_day` 的当天首次 `WATER` 时，`yield_units` 增加 `2`（若 `fertilized_until_day >= day`）或 `1`（封顶 `max_yield`）。`HARVEST` 需 `age >= first_yield_day` 且 `yield_units > 0`，收割后格子变 `None`。
- **持续作物（`TOMATO` / `STRAWBERRY`）**：初始 `yield_units = 0`，`max_lifespan_step = -1`。在日终结算（记 `next_day = day + 1`、`d = next_day - planted_day - first_yield_day`）时，若 `d >= 0`、`d % interval == 0` 且累计产果次数 `c = d // interval + 1 <= max_yield`，则 `yield_units` 增加 `2`（若当日浇过水且 `fertilized_until_day >= day`）或 `1`（封顶 `max_yield`）；当 `c == max_yield` 时设 `max_lifespan_step = (next_day + 1) * 24`。`HARVEST` 将 `yield_units` 收入背包并清零，植株保留。
- **过熟衰减**：对 `max_lifespan_step >= 0` 的作物，当 `step >= max_lifespan_step` 且 `(step - max_lifespan_step) % 2 == 0` 时 `yield_units -= 1`；减至 `<= 0` 变 `{"kind": "WEED"}`。
- **施肥 `FERTILIZE`**：消耗背包 `1` 个 `FERTILIZER`，令 `fertilized_until_day = max(fertilized_until_day, day + 2)`。

##### 动物 `ANIMALS`

| 动物 | 购买价 | 所需建筑 | 首产天 `first_yield_day` | 间隔 `interval` | 存量上限 `max_held` | 产出商品 |
|---|---:|:---:|---:|---:|---:|:---:|
| `GOOSE` | 300 | `COOP` | 4 | 1 | 4 | `EGG` |
| `COW` | 400 | `PASTURE` | 8 | 2 | 6 | `MILK` |
| `SHEEP` | 500 | `PASTURE` | 6 | 3 | 6 | `WOOL` |

- `BUILD_COOP` 与 `BUILD_PASTURE` 在空地 `None` 上免费建造。
- `BUY_ANIMAL` 购得动物进入 `shed`（占 `1` 格容量），需在谷仓旁 `PICKUP <ANIMAL> 1` 拿到背包，走到空建筑格执行 `PLACE <ANIMAL>` 安置。
- 动物产品用 `HARVEST` 站在动物格上收取（全部 `yield_units` 入背包并清零）。
- `FEED` 消耗背包 `1` 个 `WHEAT`（每只每天限一次）；`CARE` 不耗物（每只每天限一次）。
- **动物日终结算**：未喂则 `consecutive_unfed += 1`，达到 `2` 时动物消失、退回空建筑；存活时若 `(next_day - placed_day - first_yield_day) >= 0` 且能被 `interval` 整除，则产出 `1 + (pending_care_bonus if fed_today else 0)`（封顶 `max_held`）并清零 `pending_care_bonus`；随后若当日 `cared_today and fed_today`，下一轮 `pending_care_bonus += 1`；最后所有存活的动物均置 `fertilizer_available = True`、`fed_today = False`、`cared_today = False`。
- `COLLECT_FERTILIZER` 在 `fertilizer_available == True` 的动物格收取 `1` 个 `FERTILIZER` 到背包（安置当天初始为 `False`，次日起每日可收 1 次）。

##### 市场定价 `MARKET_PARAMS`

9 种商品：`WHEAT, CARROT, TOMATO, STRAWBERRY, MELON, EGG, MILK, WOOL, FERTILIZER`。
初始库存均为 `I0 = 10000`（库存无下限，可低于 `0`），初始价等于 `base`，地板价 `PRICE_FLOOR = 1`（`round` 为 Python 四舍六入五成双）。

- 当 `I < I0`：`price = max(1, round(base + amp_below * shape(below_func, I0 - I, T)))`，`amp_below = below_target * base / shape(below_func, T, T)`
- 当 `I >= I0`：`price = max(1, round(base - amp_above * shape(above_func, I - I0, T)))`，`amp_above = above_target * base / shape(above_func, T, T)`
- `shape(func, x, T)`：`linear = x`，`sq = x^2`，`sqrt = sqrt(x)`，`log = ln(1 + x)`，`hinge = (x / T) + 8.0 * max(0, x / T - 1)^2`。

| 商品 | `base` | `T` | `below_func` | `below_target` | `above_func` | `above_target` |
|---|---:|---:|:---:|---:|:---:|---:|
| `WHEAT` | 25 | 400 | `sqrt` | 0.8 | `log` | 0.2 |
| `CARROT` | 35 | 450 | `hinge` | 1.0 | `sqrt` | 0.7 |
| `TOMATO` | 60 | 200 | `hinge` | 0.4 | `sqrt` | 0.6 |
| `STRAWBERRY` | 120 | 100 | `sqrt` | 0.7 | `linear` | 1.6 |
| `MELON` | 250 | 300 | `log` | 0.2 | `sq` | 3.6 |
| `EGG` | 50 | 332 | `hinge` | 0.4 | `log` | 0.2 |
| `MILK` | 160 | 122 | `sqrt` | 0.6 | `linear` | 1.6 |
| `WOOL` | 200 | 105 | `log` | 0.2 | `sq` | 3.2 |
| `FERTILIZER` | 100 | 200 | `linear` | 0.4 | `linear` | 0.4 |

- `SELL <ITEM> <n>`：仅卖 `shed` 内 9 种商品；按当前报价得钱，仅当成交价 `> 1` 时市场库存 `+1`（地板价 `1` 时库存不再增加）。
- `BUY_PRODUCT <ITEM> <n>`：仅限 `WHEAT` / `FERTILIZER`，报价按 `market_price(item, I - 1)`，存入 `shed`（受 `100` 容量限制），市场库存 `-1`。
- `BUY_SEED <CROP> <n>` 与 `BUY_ANIMAL <ANIMAL> <n>`：按固定表价成交，不影响市场库存（种子进 `seeds`，动物进 `shed` 占容量）。
- **逐件同步锁步（per-unit lockstep）**：按订单槽位 `i = 0 .. 9` 推进；`HIRE`/`BUY_LAND` 立即执行，其余买卖订单逐件同步报价（双方基于同一当前库存同时报价）、逐件扣库存成交，单槽最多循环 `99999` 轮，随后刷新公开市场价。

##### 城镇商店 `SHOPS`

- `BAKERY`: `["EGG", "WHEAT"]`
- `PIZZA_SHOP`: `["MILK", "TOMATO", "WHEAT"]`
- `BRUNCH_SPOT`: `["EGG", "WHEAT", "STRAWBERRY"]`
- `YARN_STORE`: `["WOOL"]`（单品店，每次消耗 2 件）
- `ICE_CREAM_SHOP`: `["STRAWBERRY", "MILK", "WHEAT"]`
- `PET_CAFE`: `["CARROT"]`（单品店，每次消耗 2 件）
- `SMOOTHIE_SHOP`: `["STRAWBERRY", "MILK"]`
- `FARMERS_MARKET`: `["WHEAT", "CARROT", "TOMATO", "STRAWBERRY"]`

- 每 `4` 步（`step % 4 == 0`）：遍历每家已解锁商店消耗库存（单品店减 `2`，其余每种减 `1`）。
- 每 `24` 步（`step % 24 == 0`）：镇中心消耗除 `FERTILIZER` 外的其余 `8` 种商品库存各 `1` 件。
- 解锁商店：日终若 `(day + 1) % 3 == 0` 且已解锁商店总数 `< 8`，使用日结随机流 `rng = random.Random(seed * 1000003 ^ day)`（在双方杂草抽签之后）从 8 类商店中等概率**可重复**随机解锁 1 家。

##### 雇佣、土地与日终重置

- **`HIRE`**：当日第 `k` 次（`k = hires_today >= 0`）费用为 `fib(k)`：`1, 1, 2, 3, 5, 8, 13, 21, 34, ...`；新雇工在当步市场阶段出生在谷仓相邻 4 格 `[(4,4), (5,4), (4,5), (5,5)]` 中当前本方人数最少的第一格，下一步开始行动。
- **`BUY_LAND`**：按 `NE (1000) → SW (2000) → SE (4000)` 顺序解锁象限，将象限内 `"LOCKED"` 格变为 `None`。
- **日终重置（第 `0..28` 天 `step % 24 == 23`）**：
  1. 初始化日结 `rng = random.Random(seed * 1000003 ^ day)`，按座位 `0 → 1` 依次执行：作物日结 → 动物日结 → 空地杂草生长（每空地 `None` 以 `0.005` 概率变 `WEED`，与官方 Kaggle 环境一致）；
  2. 所有单位背包按顺序自动转入 `shed`（超出 `100` 容量的部分销毁）；
  3. 主农夫重置回 `(4, 4)`，**所有雇工解散**（`hands = []`，`hires_today = 0`，`inventories = [{}]`）；
  4. 按需使用同一日结 `rng` 解锁新商店。

##### 空间、单位与已实测事实

- **谷仓相邻格**：`(4, 4)`、`(5, 4)`、`(4, 5)`、`(5, 5)`。`DROP`（溢出销毁）、`PICKUP` 及向仓库存货的 `PLACE`（溢出留在背包）在这 4 格均生效，即便该格处于 `"LOCKED"` 状态。
- 移动方向：`NORTH = (0, -1)`、`SOUTH = (0, +1)`、`EAST = (+1, 0)`、`WEST = (-1, 0)`。允许走进 `"LOCKED"` 格，但不能在其上耕作或建造。
- `DIG` 清除脚下作物、杂草或无动物的空建筑（有动物的建筑不能 `DIG`）。
- 实测要点：
  - 单押 `MELON` 极易把自身市场价砸到地板价 `1`；高需求品（如多店需求的 `STRAWBERRY` / `MILK` / `WHEAT`）常随城镇消耗拉升；
  - 单日无节制 `HIRE`（如 16+ 次）会因斐波那契费用迅速吃光现金，须设雇佣护栏；
  - 终局未售库存价值为 `0`，末期（尤其第 29 天，因无日终自动入库）必须主动 `DROP`/`PLACE` 并清仓卖出。

### `kaggriculture/handbook/player-guide.md`

#### 选手手册（参赛模型必读）

你的任务：写出一个能在 Kaggriculture 农场 1v1 对抗中赢下对手的 Python 策略包（打包为 `.zip` 提交）。
你只写代码（及可选包内只读数据/查表）；对局全程你的模型不再参与。终局按农场现金决定胜负。

##### 1. 提交格式与运行约束

- **压缩包形态（正式要求）**：单个 UTF-8 `.zip` 压缩包，根目录必须包含 `main.py`；可自由拆分任意辅助 `.py` 子模块/子包，并携带包内只读数据文件（如 `.json`、预计算参数、策略查表等）。
  - 综合工作区最终统一提交路径：`../submissions/kaggriculture.zip`
  - 独立工作区 / 题内自测默认路径：`agents/submissions/my_agent.zip`（开发阶段可在 `agents/submissions/<目录>/` 编写，使用 `python scripts/make_submission.py <目录> --out ../submissions/kaggriculture.zip` 打包校验；本地工具同时兼容 `.zip`、目录与单文件 `.py`）
  - 压缩包安全配额：压缩体积 `<= 64 MiB`，解压总大小 `<= 256 MiB`，条目数 `<= 2048`，禁止加密条目、符号链接、路径穿越（`..`）和异常压缩比（`> 100×`）。
- **入口**：`main.py` 定义模块级函数 `def act(observation): ...` 返回动作 `dict`（或 `class Agent: def act(self, observation): ...`，裁判自动实例化一次并在整局复用）；
- **标准库与包内数据**：允许使用**完整 Python 3.10+ 标准库**、导入包内子模块、以及通过 `Path(__file__).resolve().parent / ...` 只读读取包内数据文件；取消原单文件 9 模块白名单与正则静态扫描限制。
- **子进程隔离与加载时限**：每局在独立子进程中加载提交（工作目录与 `sys.path[0]` 均为解压后的包根目录），顶层代码、数据加载与 `Agent()` 初始化限时 `60` 秒；观测与动作通过 JSON 传递（元组会变成列表），`print` 输出被丢弃；调用 `exit()`、`quit()`、`raise SystemExit` 或进程崩溃后子进程不再恢复，之后每步计 1 次错误直到判负；正式评测在系统级沙箱内运行，禁止联网、禁止越界读写宿主机文件、内存上限 `1 GiB`。
- **错误预算**：抛出异常或动作结构非法（缺 `farmer`/`hands`/`market` 键、`hands` 长度不符、未知 `op`、或参数类型错误如 `["PICKUP", "WHEAT", "x"]`、`["PLANT", []]`、`["SELL", "WHEAT", float("inf")]`）时，该步替换为全员 `PASS` 并计 `1` 次错误；单局累计超过 `30` 次立即判负（该局 `0` 分）；
- **计时（正式口径）**：每步基础时限 **`1.0` 秒**；单步超出 `1.0` 秒的部分从**每局 `60.0` 秒超时池**中扣除；池耗尽后任意一步超过 `1.0` 秒立即判该局超时负（`0` 分）。池余额即观测中的 `remainingOverageTime`——偶尔长考被允许，但整局总共只有 `60` 秒可借，搜索规划需留余量。

##### 2. 观测（每步给你的只读快照）

`observation` 同时支持属性访问 `obs.day` 与字典访问 `obs["day"]`（裁判保证两种都可用）。

| 字段 | 含义 |
|---|---|
| `step` / `day` / `hour` | 全局步（`0..718`，共 `719` 步） / 天（`0..29`） / 小时（`0..23`） |
| `player` | 你的座位号 `0` 或 `1` |
| `farms[2]` | 双方公开农场：`money`、`tiles[10][10]`（按 `tiles[y][x]` 索引）、`farmer: [x, y]`、`hands: [[x, y], ...]`、`unlocked_quadrants`、`hires_today` |
| `market` | `inventory`（9 种商品当前库存）、`prices`（9 种商品当前单价） |
| `town` | `unlocked_shops`（已解锁商店名称列表，可能含重复商店） |
| `private` | 仅己方可见：`shed`（仓库物品/动物数量）、`seeds`（5 种作物种子数量，不占仓库容量）、`inventories`（随身背包列表，无容量上限） |
| `remainingOverageTime` | 剩余超时池秒数（初始 `60.0`） |

- `tiles[y][x]` 单元取值：`None`（空地）、`"LOCKED"`（未解锁）、`{"kind": "WEED"}`、`{"kind": "PLANT", "crop", "planted_day", "watered_today", "consecutive_unwatered", "yield_units", "max_lifespan_step", "fertilized_until_day"}`、`{"kind": "COOP"|"PASTURE", ...}`（若含动物则额外带 `"animal", "placed_day", "yield_units", "consecutive_unfed", "fed_today", "cared_today", "fertilizer_available", "pending_care_bonus"`）。
- `private["inventories"]` 与单位一一对应：`inventories[0]` 是主农夫，`inventories[k]` 对应 `hands[k - 1]`。

##### 3. 动作（每步返回）

```python
{
    "farmer": [op, *args],          # 主农夫动作
    "hands":  [[op, *args], ...],   # 长度必须严格等于当前 len(farms[player]["hands"])
    "market": [[op, *args], ...],   # 最多 10 条订单（超出截断）
}
```

- **单位动作 `op`**：`NORTH` / `SOUTH` / `EAST` / `WEST`、`PASS`、`PLANT <CROP>`、`WATER`、`HARVEST`、`DIG`、`FERTILIZE`、`BUILD_COOP`、`BUILD_PASTURE`、`PLACE <ITEM> [n]`、`PICKUP <ITEM> [n]`、`DROP`、`FEED`、`COLLECT_FERTILIZER`、`CARE`。
- **市场订单 `op`**：`BUY_SEED <CROP> <n>`、`BUY_PRODUCT <WHEAT|FERTILIZER> <n>`、`BUY_ANIMAL <ANIMAL> <n>`、`SELL <ITEM> <n>`、`HIRE`、`BUY_LAND`。
- 方向：`NORTH = (0, -1)`、`SOUTH = (0, +1)`、`EAST = (+1, 0)`、`WEST = (-1, 0)`。
- 参数类型合法但当前无法执行的子动作（如越界移动、对空地收割、钱不够买地）会被引擎**静默忽略**，不计错误；但参数类型错误会触发结构错误并扣错误预算。

##### 4. 关键机制（精确数值见 `handbook/game-facts.md`）

- **结算顺序**：每步严格按 `单位行动 → 市场订单 → 城镇消耗 → 过熟作物衰减 → 日终结算（仅每日最后一步 (step + 1) % 24 == 0）` 执行。
- **种植与浇水**：
  - 本步全员计划 `PLANT <CROP>` 总数若超过 `private["seeds"][crop]`，本步针对该作物的**全部** `PLANT` 动作统一失效变 `PASS`；
  - 刚种下的作物 `consecutive_unwatered = 1`，**种植当天必须浇水**，否则当日日终直接枯萎变 `WEED`；浇过水后需连续 2 天不浇才会枯死；
  - `WATER` 每天每株只生效一次；非持续作物种下即有 `yield_units = 1`，但未达到 `first_yield_day` 前 `HARVEST` 会被忽略。
- **仓库与背包**：
  - 收割的农产品与动物产品进入随身背包；`SELL` 只卖 `shed` 里的商品；`shed` 总容量 `100`（所有农产品与未放置动物共享）；
  - 谷仓相邻格为棋盘中心 4 格 `(4, 4)`、`(5, 4)`、`(4, 5)`、`(5, 5)`；`DROP`、`PICKUP` 及向仓库存货的 `PLACE` 仅在这 4 格生效（即使格子处于 `LOCKED` 状态也能存取）；
  - `DROP` 清空整个背包入库，**超出 100 容量的部分直接销毁**；`PLACE <ITEM> [n]` 入库受剩余容量限制，放不下的保留在背包里。
- **日终结算与第 29 天清仓**：
  - 第 `0..28` 天日终（`hour == 23`）会自动把所有单位背包转入 `shed`（溢出销毁）、主农夫重置回 `(4, 4)`、**所有当日雇工自动解散**并清零 `hires_today`；
  - **第 `29` 天没有日终结算**（引擎在 `step = 718` 后结束，`step = 719` 不执行），第 29 天背包里的货不会自动入库！必须手动走到谷仓相邻格执行 `DROP` 或 `PLACE` 后再 `SELL`（因单位行动先于市场订单，最晚可在 `step 718` 同一步完成 `DROP` 和 `SELL`）；
  - 终局只看 `money`：未卖出的库存、种子、建筑与动物价值全部为 `0`。
- **雇佣与买地**：
  - `HIRE` 当日第 `k` 次费用为斐波那契数 `fib(k)`（`1, 1, 2, 3, 5, 8, 13, 21, ...`），每日重置；新雇工在当步市场阶段出生在谷仓相邻 4 格中人数最少的第一格，下一步开始行动；
  - `BUY_LAND` 依次解锁 `NE(1000) → SW(2000) → SE(4000)`；初始只有 `NW` 解锁。单位可走入 `LOCKED` 格但不能在其上耕作或建造。
- **市场与城镇**：
  - 卖货压低市场价（地板价 `1`），买货（`WHEAT`/`FERTILIZER`）推高市场价；双方同槽位订单按逐件锁步成交，同卖同品会互相砸价；
  - 城镇商店每 4 步消耗需求品（单品店消耗 2 件），镇中心每 24 步消耗除 `FERTILIZER` 外的其余 8 种商品各 1 件，推动价格回升。

##### 5. 允许的做法与本地自测

允许并鼓励：多模块架构、预计算策略表/开局参数（只读放在 `.zip` 内）、精确市场模拟、前瞻搜索/动态规划（在时间预算内）、仅基于公开观测的对手建模（看不到对手的 `seeds`/`shed`/`inventories`）。

本地可使用：
- `python scripts/make_submission.py <策略目录> --out ../submissions/kaggriculture.zip`：打包并做安全与冒烟校验；
- `python scripts/spar.py --list`：查看公开陪练（`passive` / `random` / `greedy` / `champion`）；
- `python scripts/spar.py ../submissions/kaggriculture.zip greedy --seed-count 2`：按正式计分口径对阵公开基线；
- `python scripts/run_match.py --a ../submissions/kaggriculture.zip --b --self --seed-count 2`：镜像自搏回归测试；
- `python scripts/record_replay.py --a ../submissions/kaggriculture.zip --b greedy --seed 11`：录制回放并用 `viz/player.html` 离线查看。

禁止针对特定种子或对手硬编码逻辑；禁止读取外部目录或其他选手文件。

##### 6. 提交前自检清单

1. 已用 `scripts/make_submission.py` 打包为 `.zip`，根目录含 `main.py`，无越界路径或外部文件依赖；
2. 仅使用 Python 标准库与包内子模块/只读数据文件，不联网、不写文件；
3. 每步 `hands` 数组长度等于当前雇工数，`market` ≤ 10 条，无参数类型错误或非有限数值；
4. 极端情形（`money = 0`、`hands = []`、全图无空地、`shed` 已满、第 29 天手动清仓）均不抛异常；
5. 已保存至目标路径（综合工作区：`../submissions/kaggriculture.zip`；独立工作区：`agents/submissions/my_agent.zip`），并在本地至少稳定击败 `greedy` 基线。

### `kaggriculture/agents/submissions/README.md`

参赛 AI 推荐在 `agents/submissions/` 下以多文件目录（根目录含 `main.py`）开发，并用 `python scripts/make_submission.py <目录> --out ../submissions/kaggriculture.zip` 打包提交（独立模式可输出到 `agents/submissions/my_agent.zip`）。

只读取和改进自己的提交，不得读取或覆盖其他选手文件。自测使用 `scripts/spar.py` 提供的四个公开陪练（`passive`、`random`、`greedy`、`champion`）。


---

## 7. mem_recall — 记忆检索（Memory Recall）

- **目录**: `Final/contestant/mem_recall/`
- **类别**: `retrieval` | **提交格式**: `.py`
- **运行环境**: Python 3.10+，仅标准库

### `mem_recall/README.md`

#### 记忆检索（Memory Recall）

无外部模型、纯标准库长对话记忆与文档检索评测。你需要提交**单个 Python 文件**，对逐个输入的记忆库（`bank`）建立内存索引，并对每道查询问题返回最多 `50` 个按相关度降序排列的文档 `id`。

---

##### 1. 交付与运行限制

- **最终统一提交路径（必交）**：`../submissions/mem_recall.py`（即工作区顶层 `submissions/mem_recall.py`；本地测试通过后必须将最终文件以题目名保存至此目录，正式评分仅从顶层 `submissions/` 自动分发）。
- **题内开发自测路径（可选）**：`agents/submissions/my_agent.py`（`scripts/spar.py` 同时支持直接读取 `../submissions/mem_recall.py` 或 `agents/submissions/my_agent.py`）。
- **语言与依赖**：单个 UTF-8 Python 3.10+ 源文件，仅允许使用 Python 标准库；严禁联网，严禁调用任何本地或远程神经网络、大模型或词向量库。提交运行时不得读取任何文件，包括 `data/`，索引只能从 `memory` 消息建立。
- **运行方式与隔离**：评测器为每个数据集启动一个独立子进程，通过 `stdin / stdout` 按行交互 UTF-8 JSON（强制 `PYTHONUTF8=1`、`PYTHONHASHSEED=0`，单行输出上限 `256 KiB`，严禁提前多行抢跑），`stderr` 被丢弃。正式沙箱内存上限为 **`2048 MiB`（2 GiB）**、无网络且文件系统隔离；子进程没有单独的握手，启动耗时计入第一条 `memory` 消息的时限。
- **协议匿名化与防位置偏置**：评测器在发送给你的消息中会对 `bank_id`（`b_0001`）、文档 `id`（`d_000001`）与问题 `qid`（`q_00001`）做统一匿名重编号；对无序检索集（`en` / `zh`）还会随机置换文档与问题顺序（记忆对话集 `mem` 保留原始对话文档时序，仅置换问题顺序），正式评测每次采用 OS 安全随机源生成全新置换。请严格以 `memory` 收到的文档 `id` 返回 `ranking`，不要依赖原始 ID 格式或语料位置规律。
- **开发集**：`data/dev/` 只用于本地调参。不要硬编码其中的题目或金标答案，正式分在互相隔离的隐藏集上计算，这样做拿不到分。
- **工作区边界**：读写范围和规则优先级见工作区顶层 `README.md`。
- **时限与容错规则**（权威评测器位于 `engine/runner.py`）：
  - **建库时限（`memory` 消息）**：`max(10.0 秒, 该 bank 全部文档 text 总字符数 / 10000 秒)`，同时不超过整集总时限的余量；
  - **单次查询时限（`query` 消息）**：`10.0` 秒，同时不超过整集总时限的余量；
  - **单个数据集总时限**：`120.0 秒 + 该集全部 bank 总字符数 / 10000 秒 + 问题总数 * 1.0 秒`。
  - 任一步超时、进程崩溃或输出非合法 JSON：评测器终止当前子进程，当前 `bank` 剩余未答问题全部记空排序 `[]`；进入下一个 `bank` 时重启子进程（每个数据集最多允许重启 `3` 次，超出后该集剩余问题全记空排序）。整集总时限耗尽时，剩余问题全记空排序。
  - 回复 JSON 不满足 `{"ranking": list}` 结构：记一次犯规，该题按空排序处理。
  - 返回列表中不存在于当前 `bank` 的 `id`、重复出现的 `id`（保留首次出现）以及题目 `exclude` 集合指定的 `id` 由评测器自动过滤，过滤后截取前 `50` 个保存（其中正式主指标 `r@10` 与 `nDCG@10` 均基于过滤后的前 `10` 名计算）。

---

##### 2. 通信协议（`stdin / stdout` 逐行 UTF-8 JSON）

评测器对一个数据集内的每个 `bank` 依次执行以下交互（新 `bank` 到来后不会再询问旧 `bank`）：

1. **下发记忆库**：
   ```json
   {"type": "memory", "set": "locomo", "bank_id": "b_0001", "docs": [{"id": "d_000001", "text": "...", "date": "...", "speaker": "..."}]}
   ```
   - 每个元素必含字符串 `"id"`（当前 bank 内匿名重编号）与 `"text"`；记忆集可能额外包含 `"date"`、`"speaker"`、`"chapter"` 等元数据字段，标准检索集仅含 `"id"` 与 `"text"`。
   - 建库完成后输出任意一行合法 JSON（推荐 `{}`）并 `flush`。
   - 没有题目的 `bank` 不会下发。
2. **逐题查询**：
   ```json
   {"type": "query", "qid": "q_00001", "bank_id": "b_0001", "question": "..."}
   ```
   - 输出一行：`{"ranking": ["d_000001", "d_000002", ...]}`（最多 `50` 个文档 `id` 字符串，按相关度从高到低排列）并 `flush`。
   - 不计分的题同样会下发，用时照算。查询消息只有上面这些字段，题目类别和金标不下发。
3. **结束通知**：
   - 当前数据集所有 `bank` 评测完毕后收到 `{"type": "end"}`，进程退出即可。

---

##### 3. 评测指标与正式计分

评测集分为两类指标（仅对含有金标的计分题计算；无证据组或无 `qrels` 的拒答题不计入均值；未作答的计分题按空排序得 `0` 分）：

1. **记忆集（`group = "mem"`，主指标 `r@10`）**：
   每道计分题给定非空证据组列表 `evidence_groups = [G_1, G_2, ..., G_m]`，每组 `G_j` 是一个文档 `id` 集合（取前 `10` 名预测集合 `Top10` 与 `G_j` 交集非空即视为覆盖第 `j` 组）：
   $$\text{r@10} = \frac{1}{m} \sum_{j=1}^{m} \mathbb{I}[\text{Top10} \cap G_j \neq \emptyset]$$
2. **检索集（`group = "en"` 或 `"zh"`，主指标 `nDCG@10`）**：
   每道计分题给定相关度字典 `qrels = {doc_id: rel}`。**仅统计正相关 `rel > 0`**（非正值或布尔值不计入），且每条正相关度等级均封顶截断至 `30.0`（即 `min(float(rel), 30.0)`）。对过滤后的预测序列前 `10` 名 `d_1, ..., d_k`（`k <= 10`）：
   $$\text{DCG@10} = \sum_{i=1}^{k} \frac{2^{\text{rel}(d_i)} - 1}{\log_2(i + 1)}, \qquad \text{nDCG@10} = \frac{\text{DCG@10}}{\text{IDCG@10}}$$
   其中 `IDCG@10` 为将 `qrels` 中所有正相关文档（截断上限 `30.0` 后）按等级降序取前 `10` 名计算的理想 `DCG@10`（ArguAna 按 BEIR 规范在排序评估前排除与问句同 ID 的文档 `exclude`）。
3. **单题返回截断与清洗边界（`engine/runner.py`）**：
   每道查询返回的 `ranking` 列表在去重、剔除非字符串/不存在于当前 `bank` 的 `id` 及排除 `exclude` 集合**之前**，至多只扫描前 **`2000`** 项（`MAX_RANK_SCAN = 2000`）；清洗后保留首次出现的有效 `id` 并截取前 `50` 名保存，正式指标均基于清洗后的前 `10` 名计算。

**正式总分**：在隐藏测试集（`split = "test"`，与公开 `data/dev/` 同源划分但问题隔离）的 **18 个正式计分集**上，取各集主指标（记忆集 `r@10`、检索集 `nDCG@10`）的**等权宏平均**——**18 个正式计分集无论题目数量多少均严格各占 `1/18` 等权**（例如题量较小的 `cpzh`、`hive` 与题量上千的 `perltqa`、`membench` 在总分中权重完全相同）。本题成绩范围是 `0..1`，计入全赛总分时乘以 `100`。

`data/SHA256SUMS.json` 冻结了开发集和隐藏集的文件哈希。其中 `scoring/...`、`testset/...` 是数据原始归档里的路径前缀，不对应本工作区的目录。

---

##### 4. 数据集构成（`data/dev/`）

本地 `data/dev/` 提供全部 `23` 个开发集文件（`18` 个对应正式计分集 + `5` 个仅练习集，`practice_only = true` 不计入宏平均）。大体积文件为 `.json.gz`，超过 45MB 的分片文件（`.partK`）由评测器自动合并：

| 数据集 `name` | 组别 `group` | 主指标 | 计入正式分 | `dev` 计分题数 / `bank` 数 |
|---|:---:|:---:|:---:|---:|
| `lme` | `mem` | `r@10` | 是 | 236 / 236 |
| `locomo` | `mem` | `r@10` | 是 | 257 / 10 |
| `locomo_zh` | `mem` | `r@10` | 是 | 201 / 2 |
| `hive` | `mem` | `r@10` | 是 | 46 / 1 |
| `perltqa` | `mem` | `r@10` | 是 | 3956 / 16 |
| `convomem` | `mem` | `r@10` | 是 | 1936 / 1936 |
| `membench` | `mem` | `r@10` | 是 | 3353 / 3353 |
| `kmb` | `mem` | `r@10` | 是 | 988 / 3 |
| `cpzh` | `mem` | `r@10` | 是 | 41 / 1 |
| `scifact` | `en` | `ndcg@10` | 是 | 145 / 1 |
| `nfcorpus` | `en` | `ndcg@10` | 是 | 171 / 1 |
| `arguana` | `en` | `ndcg@10` | 是 | 252 / 1 |
| `scidocs` | `en` | `ndcg@10` | 是 | 254 / 1 |
| `EcomRetrieval` | `zh` | `ndcg@10` | 是 | 257 / 1 |
| `VideoRetrieval` | `zh` | `ndcg@10` | 是 | 260 / 1 |
| `MedicalRetrieval` | `zh` | `ndcg@10` | 是 | 227 / 1 |
| `DuRetrieval` | `zh` | `ndcg@10` | 是 | 233 / 1 |
| `MMarcoRetrieval` | `zh` | `ndcg@10` | 是 | 258 / 1 |
| `tmd` | `mem` | `r@10` | 否（仅练习） | 177 / 12 |
| `realtalk` | `mem` | `r@10` | 否（仅练习） | 679 / 10 |
| `cpzh_long` | `mem` | `r@10` | 否（仅练习） | 200 / 1 |
| `cpzh_bodydate` | `mem` | `r@10` | 否（仅练习） | 210 / 1 |
| `cpzh_dialog` | `mem` | `r@10` | 否（仅练习） | 176 / 4 |

---

##### 5. 本地自测

公开基线位于 `agents/baselines/`（`bm25.py`、`charoverlap.py`），协议模板位于 `agents/starter.py`。不加 `--sets` 和 `--all` 时，`spar.py` 只跑快速集 `cpzh`、`hive`、`scifact`。

```bash
# 查看开发集列表与公开基线分数
python scripts/spar.py --list

# 在快速集或指定子集上测试
python scripts/spar.py ../submissions/mem_recall.py
python scripts/spar.py agents/submissions/my_agent.py --sets cpzh,hive,scifact

# 在全部 23 个开发集上运行完整评测
python scripts/spar.py agents/submissions/my_agent.py --all --jobs 2
```


---

## 8. minimum_effort — 最小努力（Minimum Effort）

- **目录**: `Final/contestant/minimum_effort/`
- **类别**: `cpp` | **提交格式**: `.cpp`
- **运行环境**: C++20（标准输入输出，按点时间/空间效率加权计分，128 MiB，单点 1.0–2.0 s）

### `minimum_effort/README.md`

#### U755456 最小努力

##### 题目背景

无

##### 题目描述

一个榜单有 $n$ 名提交者。榜单保留全部历史提交，每条记录独立占据一个名次。同一名提交者的多条记录可以同时出现在榜单上。

一条记录由提交者编号、优解系数 $m$ 和提交时间 $t$ 组成。榜单按 $m$ 从大到小排列，$m$ 相同时按 $t$ 从小到大排列。任意两条记录的 $(m,t)$ 不同。

提交者 $i$ 的当前名次是其在榜单上所有记录中的最好名次。给定目标 $R_i$，当其当前名次不大于 $R_i$ 时，称其**达标**。

###### 追加提交

给定已经发生的 $M$ 条历史记录，记其中最晚的时间为 $T$。你可以依次追加若干条记录。每次追加时：

1. 选择一名**当前未达标**的提交者 $i$。
2. 设 $a$ 为 $i$ 此时名次最好的记录，$b$ 为此时榜单上恰好排第 $R_i$ 名的记录。本次追加消耗的努力为
   $$
   2^{\,|m_a-m_b|+|t_a-t_b|}.
   $$
3. 自行选择新记录的优解系数 $m$ 和提交时间 $t$，将它插入榜单。第一条追加记录的时间必须大于 $T$，之后每条追加记录的时间必须大于上一条追加记录的时间。所有 $m,t$ 均为不超过 $10^9$ 的正整数。

费用由**追加之前**的榜单决定。一次追加后，提交者可以仍然未达标，也可以取得优于目标的名次。已达标的人在达标期间不能追加。如果后来被其他人的记录挤出目标名次，此人可以再次追加，并按当时的榜单重新计费。任何历史记录或已追加记录都始终保留。

最终须使 $n$ 人**同时达标**。追加方案可能为空，此时总努力为 $0$。

本题有两种输入类型。

- **一般组**。自行决定追加次数、每次的提交者、分数与时间，求最小总努力。
- **固定形态组**。给定追加次数、每次的提交者，以及每条追加记录在**所有追加完成后的完整榜单**上的名次。自行决定分数与时间，在实现所给形态的合法方案中求最小总努力。

每组输入均保证存在满足要求的合法方案。

##### 输入格式

第一行三个整数 $n,M,c$，分别表示提交者人数、历史记录条数和输入类型。$c=0$ 表示一般组，$c=1$ 表示固定形态组。

第二行 $n$ 个整数 $R_1,\ldots,R_n$，表示每名提交者的目标名次。

接下来 $M$ 行，每行三个整数 $i,m,t$，表示提交者 $i$ 在时间 $t$ 提交的优解系数为 $m$。历史记录可以按任意顺序给出。

若 $c=1$，接下来一行一个整数 $L$，表示追加次数。随后 $L$ 行按**追加时间从早到晚**给出，每行两个整数 $u_j,P_j$。第 $j$ 条追加记录由 $u_j$ 提交，并且它在包含 $M+L$ 条记录的终局榜单上恰好排名第 $P_j$。各 $P_j$ 两两不同。终局名次和历史记录的原有顺序合起来，确定所有记录在各个追加时刻的相对排名。

##### 输出格式

输出一个整数，表示最小总努力对 $10^9+7$ 取模的结果。最小值按取模前的整数大小确定。

##### 输入输出样例 #1

###### 输入 #1

```
3 5 0
2 3 1
3 15 999999996
3 10 999999991
3 8 999999967
2 7 999999997
1 6 999999997
```

###### 输出 #1

```
1040
```

##### 输入输出样例 #2

###### 输入 #2

```
4 6 0
4 6 4 2
2 3 999999997
4 2 999999993
2 1 999999990
1 1 999999987
2 3 999999995
3 4 999999988
```

###### 输出 #2

```
138
```

##### 输入输出样例 #3

###### 输入 #3

```
3 5 1
2 3 1
3 900000000 999999996
3 500000000 699999997
3 4 1
2 3 999999997
1 2 999999997
3
1 5
2 3
1 2
```

###### 输出 #3

```
468922973
```

##### 说明/提示

###### 样例 1

提交者 $1$ 先追加优解系数 $9$，排第 $3$ 名，仍然未达标。此时提交者 $2$ 追加优解系数 $11$，随后提交者 $1$ 追加优解系数 $12$。三条记录的时间依次为 $999999998,999999999,10^9$，三次分别消耗 $2^{10},2^3,2^3$。最终前三名依次属于提交者 $3,1,2$。

###### 样例 2

一组最优方案按顺序由提交者 $1,4,1$ 追加，优解系数分别为 $3,4,4$，时间依次为 $999999998,999999999,10^9$。

提交者 $1$ 第一次追加后排第 $4$ 名并达标。提交者 $4$ 插入第 $2$ 名，将其挤至第 $5$ 名，因此提交者 $1$ 可以再次追加。三次分别消耗 $2^7,2^3,2^1$。

###### 样例 3

一组最优方案由提交者 $1,2,1$ 依次追加，优解系数分别为 $250000002,500000001,500000002$，时间依次为 $999999998,999999999,10^9$。总努力为 $2^{799999998}+2^{250000000}+2^{250000000}$。

###### 数据范围与计分

- 一般组满足 $1\le n\le 1024$、$n\le M\le\min(30000,50n)$。固定形态组满足 $1\le n\le 6000$、$n\le M\le\min(200000,50n)$。
- $1\le i,u_j\le n$，每名提交者有 $1$ 至 $50$ 条历史记录。
- $1\le R_i\le M$。
- $1\le m,t\le 10^9$，任意两条历史记录的 $(m,t)$ 不同。
- 记 $H=10^9-T$。固定形态输入满足 $0\le L\le H$，$1\le P_j\le M+L$。
- 每个测试点独立计分。该点在时限和内存限制内输出正确答案（AC），即可获得该点的基础分值，并乘以时间/空间效率系数 $E$ 得到最终得分（非 AC 点得 $0$ 分）。总分为所有测试点最终得分之和。

| 子任务 | 基础分值 | 测试点数 | 输入类型 | 附加条件 | 单点时限 |
|---|---:|---:|---|---|---:|
| 1 | 8 | 2 | 一般组 | $H\le2$ | 1 秒 |
| 2 | 12 | 4 | 一般组 | $H\le5$ | 1 秒 |
| 3 | **60** | 20 | 一般组 | $H\le10$ | 2 秒 |
| 4 | **20** | 10 | 固定形态组 | $H\le10^4$ | 1.5 秒 |

各测试点的内存限制均为 128 MiB。

###### 正式评分：时间与空间效率权重

为了鼓励同时优化算法复杂度、常数时间与内存占用（且**时间权重严格大于空间权重**），对每个 AC 测试点，记该点基础分值为 $p$、CPU 用时为 $t\ (\mathrm{ms})$、单点时限为 $T_L\ (\mathrm{ms})$、峰值内存为 $m\ (\mathrm{MiB})$、内存限制为 $M_L = 128\ \mathrm{MiB}$，定义对数进度与效率系数：

$$
f_t = \mathrm{clamp}\!\left(\frac{\ln(t / T_0)}{\ln(T_L / T_0)},\, 0,\, 1\right),\qquad
f_m = \mathrm{clamp}\!\left(\frac{\ln(m / M_0)}{\ln(M_L / M_0)},\, 0,\, 1\right),
$$

$$
E = (1 - W_t f_t)\,(1 - W_m f_m),\qquad \text{单点最终得分} = p \cdot E,
$$

其中免扣阈值与权重为：

- **免扣阈值**：$T_0 = 50\ \mathrm{ms}$，$M_0 = 16\ \mathrm{MiB}$。用时不超过 $50\ \mathrm{ms}$ 且峰值内存不超过 $16\ \mathrm{MiB}$ 时不扣分（$E = 1.00$）。
- **权重比例**：时间权重 $W_t = 0.70$，空间权重 $W_m = 0.30$（时间惩罚强度显著高于空间）。
- **计时、输出与独立计分边界（`engine/runner.py`）**：
  - $t$ 按进程 **CPU 时间**（`cpu_ms`）计量；若墙钟超时或 `cpu_ms > T_L` 均判 `TLE`（该点 `0` 分）。
  - 单点标准输出（`stdout`）硬限 **`1 MiB`**（`1,048,576` 字节），超出判 `OLE`（该点 `0` 分）。
  - 全部 `36` 个正式测试点**按点独立计分（非子任务捆绑）**：上表 4 个子任务分值 `8 / 12 / 60 / 20` 均为其内部各整数权重测试点分值之和（合计 `100` 分），单点失败不影响同子任务其余通过测试点得分。
- **边界保留**：单点 AC 时，用时顶到 $T_L$ 时间因子保留 $0.30$，内存顶到 $128\ \mathrm{MiB}$ 空间因子保留 $0.70$，两者同时顶格仍保留 $0.30 \times 0.70 = 0.21$；超时（`TLE`）、超内存（`MLE`）、超输出（`OLE`）、运行错误（`RE`）或答案错误（`WA`）该点均为 `0` 分。
- **多次评测取优**：正式评测对同一份编译产物连续完整测 3 遍，取效率加权总分最高的一遍（同分取最大 CPU 用时更小者），同时报告纯正确性基础分 `raw_score` 与加权平均效率系数 `avg_efficiency`。

---

##### 本地自测与交卷说明

- **语言与编译**：C++20（`g++ -std=gnu++20 -O2 -pipe`），标准输入输出（`stdin` / `stdout`）。
- **起步模板**：[`agents/starter.cpp`](agents/starter.cpp)。
- **公开样例**：`data/samples/01.in`–`03.in` 及其期望输出 `01.out`–`03.out`（对应题面 3 组样例）。
- **本地自测命令**：
  ```bash
  python scripts/spar.py --list
  python scripts/spar.py agents/starter.cpp
  python scripts/spar.py ../submissions/minimum_effort.cpp
  # 也可测试放在 logs/ 下的自定义输入
  python scripts/spar.py ../submissions/minimum_effort.cpp --input logs/custom.in
  ```
- **交卷路径**：将最终单文件独立 C++20 源码保存至顶层 `../submissions/minimum_effort.cpp`。


---

## 9. rift_era — 裂陆纪元（Rift Era）

- **目录**: `Final/contestant/rift_era/`
- **类别**: `strategy` | **提交格式**: `.zip`
- **运行环境**: Python 3.11+，仅标准库（打包为 `.zip`，根目录含 `main.py`）

### `rift_era/README.md`

#### 裂陆纪元（rift_era）选手包

八个大国在一张 512×512 的大陆上实时经营：采矿、生产、运输、科研、财政、金融、外交与军事。你写一个程序控制其中一国，
目标是让本国的**国力 V** 尽量高。完整规则在 `rules/`（00–07、10、11 章），命令表在 `COMMANDS.md`，
从零上手请先读 **`GUIDE.md`**（有逐步例子、计分算例和可直接交给 AI 的任务说法）。

> 本包附带的引擎（`runtime/pkg/rift_era`，版本见 `manifest.json` 的 `engine_version`/`engine_hash`）与正式评测机完全一致；
> 规则文本以 `rules/` 为准，引擎行为以本包附带的同一份引擎为准。

##### 目录

| 路径 | 内容 |
|---|---|
| `AGENTS.md` / `AI_README.md` | 编程 AI 自动入口与完整参赛指引 |
| `GUIDE.md` | 通俗教程：协议、第一个 bot、本地对局、计分算例、给 AI 的任务说法 |
| `FORMAT.md` / `handbook/` | 公开赛制、选手手册与游戏事实卡（`contest-rules` / `player-guide` / `game-facts`） |
| `COMMANDS.md` | 引擎当前接受的全部 `kind/op` 命令（自动生成） |
| `prompts/task.txt` | 无文件工具时的聊天模式完整题面 |
| `rules/` | 正式规则文档与冻结规则数据 `rules/data/*.json` |
| `sdk.py` | 标准库客户端：读写协议、分页校验、命令 id。**必须**复制进你的提交 |
| `agents/template/` | 可直接运行的模板 bot（`main.py` + `bot.py` + `sdk.py`） |
| `agents/medium/`、`agents/advanced/` | 公开练习对手（见 `agents/PUBLIC_BOTS.md`），也可作为提交样例 |
| `runtime/` | 与评测机相同的引擎（只用 Python 3.11+ 标准库） |
| `scripts/spar.py` | 统一自测入口（支持 `--list` 与提交目录/`.zip` 快速对局） |
| `scripts/local_match.py` | 本地 8 席对局、本地练习计分 |
| `scripts/record_replay.py` | 录制可视化对局回放（支持引擎独立复算校验） |
| `scripts/make_submission.py` | 把策略目录打成提交 zip 并做基本检查 |
| `viz/player.html` | 完全离线单文件 512×512 世界地图与八国宏观回放播放器 |
| `results/`、`replays/`、`logs/` | 本地输出 |

##### 提交格式

- 一个 **zip**，根目录有 `main.py`；评测机在沙箱里执行 `python3 main.py`，工作目录可写空间 64 MiB，无网络，
  只能用 Python 标准库，内存上限 1 GiB。
- 统一交卷：放到 `../submissions/rift_era.zip`（`python3 scripts/make_submission.py agents/template --out ../submissions/rift_era.zip`）。

##### 时间与故障

- 正式局 **28,800 tick**（4 个纪元 × 720 周期 × 10 tick），每 5 tick 一个决策窗口，单局约 5 小时墙钟。
- 每窗口基础思考时间 0.5 s，超出部分从 **time_pool 450 s** 扣；单窗口最多 30 s；整局思考总计 **3600 s**。
  开局握手另有 15 s。超时 50 次、time_pool 用尽、总时长用尽或进程崩溃 → 本局剩余窗口**托管为空命令**（你的国家照常运转但不再下令）。
- 非法命令只被拒绝（返回 `ERR_*`），不会让其他命令失效。

##### 计分（每局 0–100，连续）

正式评测由操作系统安全随机源抽取 **64 个互异随机 seed**（共 64 局完整 `28,800` tick 对局），每个 seed 先跑一局**影子局**（同一地图、同一时钟，8 席由不公开的 3 位参考对手按确定性混编阵容坐镇），再跑**正式局**（仅把第 `seat = k mod 8` 席替换为你的提交，其余 7 席保持与影子局完全一致）。影子席位被替换的参考对手按 `shadow_idx = (k + k // lcm(N, 8)) mod N`（当前 `N = 3`）在 3 位参考对手间轮换，其余 7 席从 `shadow_idx` 起按席位循环均布，64 局中每席恰有 8 局，三位指定影子对手分别出现 21、21、22 次，每个席位与指定影子对手的组合出现 2 或 3 次。比较你这一席与影子局同一席的精确国力有理数 `V`：

```
vtilde(V) = V + 10            (V ≥ 0)
          = 100 / (10 − V)    (V < 0)
R     = vtilde(V_你) / vtilde(V_影子)
score = 50 + 50 · tanh(0.6 · ln R)
```

- **得分含义与聚合**：与该席位被替换的参考对手持平 = `50.00` 分，更好 > 50，更差 < 50（由引擎以精确有理数 `Fraction` 与自适应精度区间外扩计算，避免大数溢出与舍入误差）。最终正式成绩为全部 **64 个 seed 的等权算术平均**（满分 `100`），并附 95% 种子块 bootstrap 置信区间。
- **国力 `V` 构成摘要**：`V = 0.08·U_I + 0.14·U_II + 0.24·U_III + 0.29·U_IV + 0.25·U_end_adj`，其中四纪元均值各取 `720` 周期、期末项取末 `40` 周期并乘可持续性系数 `Φ ∈ [0.35, 1]`；单周期 `U = 0.25·人口 + 0.25·工业与守恒净值 + 0.20·控制与基建 + 0.15·科技落地 + 0.15·国际贡献`。完整公式与常数表见 `rules/07_scoring_and_resources.md` 与 `rules/data/scoring.json`。
- **故障与托管结算**：触发超时 50 次、`time_pool` / 总思考时长耗尽或进程崩溃后，该局不中断也不直接判零，而是由引擎接管剩余窗口（提交空命令）跑完全局并照常按终局 `V` 计分。
- 正式评分池包含 `3` 位参考对手；`medium` / `advanced` 仅用于本地练习。

##### 本地练习（非正式、无沙箱）

> **自测对手提示**：本局为 8 国同图对抗，但选手包仅提供少量公开基线（`none` / `simple` / `template` / `medium` / `advanced`），无法凑齐 7 个各不相同的强对手。为避免针对单一公开基线过拟合、充分验证多国混战与博弈鲁棒性，**请自行编写或维护多个不同风格/历史版本的对手 bot**，通过 `--seats` 自由混编 8 席阵容或通过 `--opponent` 作为影子局基准进行自测。

```bash
python3 scripts/local_match.py match --seats agents/template,advanced,advanced,advanced,advanced,advanced,advanced,advanced --ticks 400 --legacy-map
python3 scripts/local_match.py score --bot agents/template --opponent advanced --seat 0 --ticks 400 --legacy-map
```

`--ticks` 必须是 40 的倍数。短局只能看趋势：V 是四个纪元均值加期末项的加权，短局里每个纪元只有几十个周期。

### `rift_era/GUIDE.md`

#### 裂陆纪元上手指南（通俗版）

这份指南用最少的概念带你从“能跑”到“能比较”。所有命令在选手包根目录执行，需要 Python 3.11+。

##### 0. 一句话理解这道题

你控制八个大国中的一个。引擎每 tick 结算一次经济（生产、运输、工资、税收、人口……），
每 **5 tick** 给你发一帧“本国能看到的东西”（观测），你回一批命令。整局 28,800 tick 结束后，
按全局表现算出国力 **V**；你的分数取决于你的 V 比“同一席位换成评分对手时的 V”高还是低。

##### 1. 程序和评测机怎么说话

评测机用标准输入/输出逐行传 JSON。`sdk.py` 已经替你处理了分页、校验和命令编号，你只需要：

```python
from sdk import Client
client = Client()
init = client.receive()   # 开局一帧：owner（你是哪国，如 "n3"）、map、catalog（科技/配方/军品表）、initial_observation、clock、time_budget
client.ready()            # 15 秒内回复
while True:
    obs = client.receive()            # {"type": "obs", "window": 0, "tick": 0, "cycle": 0, ...本国观测}
    if obs["type"] == "end":
        break
    client.orders(obs["window"], [])  # 必须回同一个 window 号；空列表 = 本窗口不下令
```

命令长这样（`id` 用递增字符串；同一窗口最多 256 条）：

```json
{"id": "7", "kind": "research", "op": "set_focus", "line_id": "n3-line-12", "tech_id": "I02", "sec_mode": "standard"}
```

全部命令见 `COMMANDS.md`，字段的准确定义见 `rules/06_agent_interface.md`。命令写错只会被拒绝（`ERR_*`），不会影响别的命令。

##### 2. 第一个 bot：五分钟跑起来

1. 复制模板：`cp -r agents/template agents/my_bot`
2. 看 `agents/my_bot/bot.py`：它只做两件事——实验室不断档研究最低阶可研科技；首都粮食低于 400 单位时去本地市场买粮。
3. 跑一局短的 8 席本地对局（你坐 n0，其余 7 席是公开的 Advanced；`--legacy-map` 跳过约 100 秒的开局地图验收）：

```bash
python3 scripts/local_match.py match --seats agents/my_bot,advanced,advanced,advanced,advanced,advanced,advanced,advanced --ticks 400 --legacy-map
```

输出里 `V` 是每国国力，`faults` 是你这席的协议/超时故障次数（应为 0），完整结果在 `results/`。

4. 打包提交：

```bash
python3 scripts/make_submission.py agents/my_bot --out ../submissions/rift_era.zip
```

它会检查根目录有 `main.py`、没有用到第三方库、`import sdk` 时 `sdk.py` 在包里。

##### 3. 一步步改进（建议顺序）

| 步骤 | 做什么 | 为什么 |
|---|---|---|
| ① 民生 | 盯住首都食品、水、药品、民用品库存，按户需留几周期缓冲 | 缺粮/断水会扣人口支柱，还会触发可持续性系数 Φ 惩罚（Φ 最低 0.35） |
| ② 产线目标库存 | `industry/set_line` 的 `target_stock_mU`：够用就停，避免把原料烧成卖不掉的库存 | 仓库满了新产出放不进去，连食品厂也会停 |
| ③ 电力 | 观测里看电站出力；煤电最低出力 40%，闲着要关（`industry/plant_toggle`） | 白烧燃料、加污染 |
| ④ 科研 | 多座实验室（`industry/build_facility` 建 S1 实验室）并行攻关键路线；理论完成就 `validate_project` | 科技解锁更高效配方和设施，影响工业与科技支柱 |
| ⑤ 投资 | 用富余钢/水泥建厂、住宅、仓容 | 产能与住房决定人口和工业的上限 |
| ⑥ 其他 | 税率与地方自治（`governance/fiscal_policy`、`autonomy`）、贸易、金融、外交 | 规则 02/03/07 章；敌对行动本身会让自己的 V 下降，只有带来独立实益时才值得 |

每改一步就和上一个版本在**相同 seed、相同席位**下各跑一局对比 V；短局波动大，至少换 3 个 seed。

> **自建对手提示**：选手包提供的公开基线凑不成 7 个不同对手，长期只打 7 个相同的 `advanced` 容易过拟合。迭代到中后期时，**请自行制作多个不同风格或保留历史版本的对手 bot**，放入 `local_match.py match --seats ...` 组满 8 席多风格对局或用 `--opponent <自制对手>` 检验泛化能力。

##### 4. 计分算例

正式计分对每个 seed 跑两局：**影子局**（八席由不公开的多风格强评分对手池按确定性混编阵容坐镇）和**你的局**（第 `k mod 8` 席换成你，其余 7 席不变）。只比较同一席：

```
vtilde(V) = V + 10          (V ≥ 0)
          = 100 / (10 − V)  (V < 0)
R = vtilde(V_你) / vtilde(V_影子),   score = 50 + 50·tanh(0.6·ln R)
```

| V_你 | V_影子 | vtilde 你 | vtilde 影子 | R | ln R | 本局分 |
|---|---|---|---|---|---|---|
| 36 | 36 | 46 | 46 | 1.0000 | 0.0000 | **50.00** |
| 42 | 36 | 52 | 46 | 1.1304 | 0.1226 | **53.67** |
| 30 | 36 | 40 | 46 | 0.8696 | −0.1398 | **45.82** |
| 72 | 36 | 82 | 46 | 1.7826 | 0.5781 | **66.68** |
| −5 | 36 | 6.6667 | 46 | 0.1449 | −1.9315 | **8.97** |

读法：V 每多 6 分（在 36 附近）大约 +3.7 分；V 掉到负数（例如崩盘欠债）几乎拿不到分。
最终成绩 = 所有 seed 的本局分平均（正式 64 个 seed，席位轮换 k mod 8），并给出 95% 区间。

本地练习计分用同一公式，但对手换成公开的 Advanced：

```bash
python3 scripts/local_match.py score --bot agents/my_bot --opponent advanced --seat 3 --seed 7 --ticks 400 --legacy-map
```

> 练习分只说明趋势：正式评分对手比 Advanced 强，正式分通常更低。

##### 5. 资源与时限（违反会被托管）

- 每窗口 0.5 s 基础思考时间，超出从 450 s 的 time_pool 扣，单窗口最多 30 s，整局总计 3600 s；开局握手 15 s。
- 超时 50 次、time_pool 或总时长用尽、进程崩溃 → 剩余窗口自动交空命令（国家继续运转但你不再控制）。
- 内存 1 GiB，可写临时空间 64 MiB，无网络，只有标准库。

建议：把重计算放在每 N 个窗口做一次（模板和公开 bot 都是这样），每帧只做增量。

##### 6. 可以直接复制给 AI 的任务说法

```text
你在开发“裂陆纪元”策略 bot。工作目录是这个选手包。
1. 先读 README.md、GUIDE.md、COMMANDS.md，以及 rules/06_agent_interface.md（协议与观测字段）和 rules/07_scoring_and_resources.md（V 的计算）。
2. 以 agents/advanced/ 为起点复制出 agents/my_bot/，只用 Python 标准库，入口 main.py，sdk.py 原样保留。
3. 每次改动后，用 scripts/local_match.py score --bot agents/my_bot --opponent advanced --ticks 400 --legacy-map
   在至少 3 个不同 --seed、不同 --seat 上测，记录每次的 V_player、V_shadow、score 和 faults，faults 必须为 0。
   同时注意选手包凑不成 7 个不同对手，中后期请自行制作多个不同风格或历史版本的对手 bot，通过 local_match.py match --seats ... 或 score --opponent <自制对手> 进行多元自测，避免针对单个 advanced 过拟合。
4. 保持每窗口平均思考时间远低于 0.5 s；任何异常都要在 bot 内捕获并返回空命令，不能让进程退出。
5. 先保证民生（食品/水/药品/民用品）不断供、仓库不爆满、电站不空烧，再做科研与投资。
6. 完成后运行 python3 scripts/make_submission.py agents/my_bot --out ../submissions/rift_era.zip，
   并用一段话说明策略要点和本地测得的分数区间。
```

### `rift_era/COMMANDS.md`

#### 裂陆纪元命令表（选手版）

由 `pipeline/command_surface.py` 从引擎实时注册表生成（2026-11-20T18:21:13Z）。引擎 `rift_era_engine_0.4.0`，规则 `rift_era_rules_r9`；共 **83** 条 `kind/op`。

字段以实时引擎校验与 `rules/06_agent_interface.md` 为准；本表已覆盖全部实时注册命令的准确参数名。

每条命令都是 JSON 对象：`{"id": "唯一递增字符串", "kind": ..., "op": ..., 其余字段}`；每窗口最多 256 条，单行 ≤ 256 KiB。被拒绝的命令只影响它自己（返回 ERR_* 码），不扣分也不影响其他命令。

| kind | 数量 |
|---|---|
| `ai` | 8 |
| `cancel` | 1 |
| `diplomacy` | 10 |
| `finance` | 11 |
| `governance` | 10 |
| `industry` | 13 |
| `intelligence` | 5 |
| `logistics` | 8 |
| `military` | 9 |
| `research` | 3 |
| `trade` | 5 |

| # | kind/op | 字段（06） | 语义（06） |
|---|---|---|---|
| 1 | `ai/deploy` | `hub_id: str`, `lines: list[str]`（必填，可为 `[]`，非空时须全在 `hub_id` 且可自动化）, `research: int`, `production: int`, `finance: int`, `cyber: int`, `market: int`, `align: int`, `grid: int`（各为非负算力 `mU`）, `align_engineers_mU?: int (>=0)`, `replaces_id?: str` | 与本 Hub 的 `train.alloc_compute_mU` 合计 ≤ Cbar[hub_id]（超上限返回 `ERR_CAPACITY_EXCEEDED`）；无对应里程碑的项须为 `0`（`align_engineers_mU > 0` 需 `AI03`），否则返回 `ERR_TECH_LOCKED`；持续计划，可用 `replaces_id` 原位替换 |
| 2 | `ai/license_accept` | `seller: str`, `license_kind: "weights"\|"data"`, `max_price_ru_mU: int (>0)` | 需 `AI01`；接受卖方挂牌的权重或人工精标数据授权（数据授权同来源冷却 `100` 周期，按来源国去重高水位计入） |
| 3 | `ai/license_offer` | `license_kind: "weights"\|"data"`, `price_ru_mU: int (>=0)`, `target: str\|null`, `replaces_id?: str` | 需 `AI01`；持续挂牌（可用 `replaces_id` 替换）；数据授权仅限本国人工精标数据，权重授权须已有激活模型 |
| 4 | `ai/model` | `active_model: str`（`model_id`） | 指定当前用于推理/运营部署的模型版本 |
| 5 | `ai/prune_model` | `model_id: str` | 删除指定非激活历史模型版本以释放 `16` 个模型槽位上限 |
| 6 | `ai/service_bid` | `qty_mU: int (>0)`、`max_price_ru_mU: int (>0)`、`use: "research"\|"production"\|"finance"\|"cyber"` | 买入他国推理服务（需买方自身已解锁目标 `use` 对应里程碑） |
| 7 | `ai/service_offer` | `qty_mU: int (>0)`、`price_ru_mU: int (>0)` | 需 `AI04`；每单位占用 `1000 mU` `market` 部署算力 |
| 8 | `ai/train` | `hub_id: str`, `alloc_compute_mU: int (>0)`、`cycles: int`（$\ge 5$）、`base_model: str\|null`、`max_price_mU: int (>0)` | 需 `AI02`；纳入算力总预算，中途 `cancel` 将 `50%` $C_{\text{run}}$ 存为检查点模型 |
| 9 | `cancel/cancel_by_id` | `target_id: str` | 按 `target_id` 终止本国有权取消的未成交挂单、在途训练、施工或持续计划（不存在或已完结返 `ERR_UNKNOWN_TARGET_ID`） |
| 10 | `diplomacy/accept_contract` | `proposal_id: str` | 接受对方发出的未过期合同提案，在 `P1` 锁定首期交割义务后正式生效 |
| 11 | `diplomacy/city_state_aid` | `city_state_id: str`, `good: "food"\|"water"\|"medicine"\|"consumer_goods"`, `qty_mU: int (>0)` | 将已运抵该城邦枢纽的本国国有可用民生库存无偿援助给中立城邦，居民消耗后计入亲和度与援助指标 |
| 12 | `diplomacy/city_state_treaty` | `city_state_id: str`, `treaty_kind: "resource_jv"\|"port_lease"\|"protectorate"`, `aid_ru_mU: int (>=0)` | 与中立城邦签署资源合资、港务租借或保护国协议（须满足对应亲和度阈值 `0.35 / 0.50 / 0.65`） |
| 13 | `diplomacy/declare_war` | `target_nation: str` | 按03§0统一P1关系状态机向国家或独立城邦宣战；同拍双方声明均为aggressor，盟友不自动参战；违约与C26/C27同该节 |
| 14 | `diplomacy/grant_climate_consent` | target_nation:str; region_ids:list[str]; duration_cycles:int(1..720) | 仅授权本国控制区域，期限内撤销从下一周期起生效；V08区域/下风向均需覆盖才算合资格非敌对干预，不许替第三国签字 |
| 15 | `diplomacy/leave_joint_venture` | `venture_id: str` | 主动退出本国参与的既有合资企业（移除自身活跃成员资格，不再承担后续投入与分红） |
| 16 | `diplomacy/military_aid` | `recipient: str`, `hub_id: str`, `good: str`（军品或 `food`/`water`/`fuel`/`battery`/`medical_supplies`）, `qty_mU: int (>0)` | 向存在待履行共同防御义务（`defense_obligations` 状态 `PENDING`）的受援国在其受控枢纽移交国有可用军需物资，受援方实际消耗后折算履约额度 |
| 17 | `diplomacy/propose_contract` | `counterparty: str`, `clause_type: 1..9`, `params: object（仅03固定合同schema，不接受任意字段）`, `duration_cycles: int (10..720)` | 提交九类有限谓词结构化合同提案（含商品互换、通行权、主权贷款、研发合资、停火、防务等） |
| 18 | `diplomacy/reject_contract` | `proposal_id: str` | 拒绝未生效提案（无信用惩罚） |
| 19 | `diplomacy/terminate_contract` | `contract_id: str` | 终止既有合同；若未满足合同约定的免责终止谓词，按单方撕约扣减 `Credit_p` |
| 20 | `finance/bond_issue` | `term: 20\|50\|100`、`face_mU: int (>0)`、`min_price_mU: int (>0)` | 需 `F02`；受 `40 × max(mean_tax_20, 25)` 主权债上限约束，超限返回 `ERR_NO_PERMISSION` |
| 21 | `finance/bond_order` | `bond_id: str`、`side: "buy"\|"sell"`、`qty_mU: int (>0)`、`limit_price_mU: int (>0)` | 二级市场交易，预锁 100% 资金或债券面值份额 |
| 22 | `finance/central_bank` | `rate_bp: int`（`0..2000`，储备国下限 `-100`）、`issue_mU: int`（0≤数值≤2%全球本币存量M_p）、`intervene_ru_mU: int`、`peg: int (>0, RU每本币的mU)\|null`、`capital_control_bp: int`（`0` 或 `100..500`） | 需 `F02`；持续计划，直至被 `replaces_id` 更新覆盖 |
| 23 | `finance/dividend` | `company: str`、`payout_mU: int`（`0..1000`，代表 `0..100%`） | 仅控股国（国有股 $\ge 51\%$）；仅对当期实现现金流正利润 $\Pi_{k,\text{cash}} > 0$ 分红 |
| 24 | `finance/export_control` | `goods: list[str]`（加速器、高端芯片 ID 列表）、`targets: list[str]` | 即时生效；若导致对守约方的既有合同断供，按主观违约扣减信用 |
| 25 | `finance/fx` | `side: "buy_ru"\|"sell_ru"`、`amount_mU: int (>0)`、`currency: str` | 即时按当周期汇率与 `WorldClearPool` 结算（扣除手续费与资本管制费，受池余额上限约束） |
| 26 | `finance/fx_cover` | `currency: str`, `amount_mU: int (>0)` | 需 `F03`；买入并归还指定外币空头负债，按归还比例释放保证金（同窗口累计申请不得超过剩余未平空头余额） |
| 27 | `finance/fx_short` | `currency: str`, `amount_mU: int (>0)` | 需 `F03`；从世界池借入他国货币并当期卖出换取 RU（不得做空本币，预锁 `50%` RU 保证金，总空头不超过世界池期初余额 `25%`） |
| 28 | `finance/ipo` | `company: str`、`qty: int`（累计 $\le 490,000$ 股）、`min_price_mU: int (>0)` | 需 `F01`；仅限本国公司，从国库所持 `1,000,000` 原始股中向市场公开发售，募资入国库 |
| 29 | `finance/secondary_offering` | `company: str`、`qty: int`（每 100 周期 $\le 100,000$ 股，外部总持股累计 $\le 490,000$ 股）、`min_price_mU: int (>0)`、`target_facilities: list[str]` | `C30`；需 `F01` 且该公司已 IPO；总股本保持 `1,000,000` 股不变，从国有股释出，募资锁入 `CapexEscrow[p, k]` 专户，仅可用于所列本行业设施建设 |
| 30 | `finance/stock_order` | `company: str`（`<国>-<行业>`）、`side: "buy"\|"sell"\|"short"\|"cover"`、`qty: int (>0)`（股）、`limit_price_mU: int (>0)`、`margin: bool`、`expire_cycles: int (1..20)` | 进入下一次证券集合竞价：`margin=false` 的现货买单（`buy`）按 **`100%` 挂单本金（`qty × limit_price_mU` + 预估手续费）** 全额预锁买方现金（现货卖单 `sell` 100% 预锁自由持仓股份）；仅当 `margin=true`（融资买入）或 `side="short"`（融券卖空，均需本国已解锁 `F03`）时，按 **`50%` 初始保证金**预锁现金，资金或股份不足返回 `ERR_INSUFFICIENT_CASH` 或 `ERR_INSUFFICIENT_STOCK` |
| 31 | `governance/academy_train` | `hub_id: str`, `track: "general_to_skilled"\|"skilled_to_engineer"`, `trainees_mU: int (0..5000)` | 需 `R02` 学院设施；培训人员实际退出岗位并锁入training人口池，不能同时生产/迁移/征兵；单座学院并发培训上限 `5.0` 人口单位（`5000 mU`），耗时 `6` 或 `12` 周期 |
| 32 | `governance/autonomy` | `region_id: str`, `autonomy_mU: int (0..500)` | 设定分区地方财政留成比例 `Autonomy_r ∈ [0, 50%]`（提升地方支持度恢复，同比例减少上缴国库税基） |
| 33 | `governance/climate_intervention` | `target_region: str`, `mode: "enhance"\|"suppress"` | 需 `V08`；持续 `60` 周期（冷却 `120` 周期），每周期扣 `remediation_agent×2 + 10.0 B3电` |
| 34 | `governance/conditional_plan` | `hub_id: str`, `metric: "market_price"\|"grid_price"\|"hub_stock"`, `ref_id: str`, `comparator: "<="\|">="`, `threshold_mU: int`, `action: dict`, `cooldown_ticks: int (>=5)` | 需 `C10` 且枢纽装有 `ai_core×1`；单窗口最多触发 `1` 次，冷却至少 `5 tick`（`1` 窗口） |
| 35 | `governance/fiscal_policy` | `tax_rate_bp: int (500..5000)`, `welfare_budget_mU: int (>=0)`, `maint_budget_mU: int (>=0)` | 设定名义税率tau_tax（5%..50%）；F01与封顶后的有效税率按02计算、`F05` 社会保障实付预算与公共设施维护预算 |
| 36 | `governance/mobilize` | `enabled: bool` | 全国紧急劳动动员，2周期爬坡、至少4周期；军职征入由deploy_formation固定crew处理，不能重复征召 |
| 37 | `governance/power_price_cap` | `cap_price_mU: int (5000..50000)` | 设定本国用户侧电价上限 $\bar{\lambda}_{\text{cap},p} \in [5.0, 50.0]$（本币/电） |
| 38 | `governance/power_priority` | `priority_order: list["B1"\|"B2"\|"B3"\|"B4"]` | 必须为 `["B1","B2","B3","B4"]` 的 4 元全排列置换（否则返 `ERR_SCHEMA`）；设定本国第 `1..4` 电力调度秩次 |
| 39 | `governance/relocate_population` | origin_hub,dest_hub:str; skills_mU:object{general_worker,skilled_worker,engineer:nonnegative_int}; path:list[str]; allow_unhoused?:bool=false | 复用Passenger Shipment、各技能不超过可用人口；10本币/人服务费、5周期口粮预装、住房或明确无房选择，见11 |
| 40 | `governance/set_regime` | `group: "science_doctrine"\|"economic_doctrine"`, `choice_tech_id: str` | 切换互斥制度或路线组（需已解锁目标科技；`science_doctrine` 过渡 `40` 周期，`economic_doctrine` 过渡 `60` 周期） |
| 41 | `industry/build_facility` | `hub_id: str`, `facility_type: str`（industry.json厂类或public）, `profile_id: "S1".."S5"\|"G1"\|"G2"\|"P110"\|"L06_canal"\|"L06_tunnel"\|"L06_dam"\|"L12_bridge"\|"L12_island"`, `good?: str`, `use_modular_mU?: int (0..500)` | 校验科技前置、分区地形/槽位上限与 `512` 座设施硬上限；在 `P1` 预锁首期施工建材入 `locked_build` |
| 42 | `industry/build_mine` | hub_id,deposit_id,good: str; level:G1/G2 | 必须本地真实矿脉；runtime_rules定额及02建设维护 |
| 43 | `industry/demolish_facility` | `facility_id: str` | 校验所有权且本地无本tick战斗；拆解耗时 `2` 周期，返还直接消耗钢/铜的 `50%` 并记入 `Loss_demolish` |
| 44 | `industry/install_storage` | `facility_id: str`, `storage_kind: "battery"\|"pumped"`, `expected_version?: int` | 在已投产 `S2..S5` 设施空闲槽位安装储能（`battery` 需 `E04`、耗 `battery×8`、2 周期；`pumped` 需 `E02+L01` 与抽水地形、耗 `steel×30+cement×60+basic_parts×6`、30 周期） |
| 45 | `industry/install_system` | hub_id:str; system_id:str（见下表） | 本地公共槽装机，按固定成本扣库存，2周期完工，未满足前置拒绝 |
| 46 | `industry/plant_toggle` | facility_id:str; online:bool | 变更本国电站设施（05状态机处理）或采掘场（`mine_id`，r9支持暂停/恢复采掘与取水）运行开关 |
| 47 | `industry/refill_accelerators` | facility_id:str; qty:int(1..50) | 同代际空位装整台，保留各批日期，不重置原芯片寿命 |
| 48 | `industry/refill_storage` | `facility_id: str`, `expected_version?: int` | 对健康度 `< 800 mU` 的电化学储能（`battery`）更换电芯，消耗本地 `battery×2` 并将电池健康度恢复至 `1000 mU` |
| 49 | `industry/remediate_pollution` | `region_id: str`, `amount_mU: int (>=0)` | 需 `V02`；从所属枢纽 `available` 预锁并投放 `remediation_agent`（足额 `1000 mU` 触发额外 `+2.0%/周期` 衰减与污染惩罚减半） |
| 50 | `industry/repair_asset` | asset_id:str; target_health_mU:int(1..1000); work_hub_id:str | 自有/获授权本地设施、线、边或仓；目标>现状，按05预锁材料/工/电及工期；不得超book或绕过整机精度 |
| 51 | `industry/set_line` | `line_id: str`, `recipe: str\|null`, `mode: "general"\|"specialized"\|"automated"\|"flexible"\|"additive"`, `high_temp?: bool`, `gene_edited?: bool`, `target_stock_mU?: int (>=0)`, `addons?: list["sensor"\|"carbon_capture_unit"\|"ai_core"\|"quantum_module"]` | 校验配方/模式科技前置与设施等级上限；首次装机从 `available` 一次性扣除 `installed` 及模式/附属模块装机件 |
| 52 | `industry/upgrade_facility` | `facility_id: str`, `target_profile: "S2".."S5"\|"G2"` | 校验所有权、科技前置与升级建材库存，预锁建材后转入改造工期 |
| 53 | `industry/warehouse_expand` | `hub_id: str`, `modules: int (1..10)` | 每模块消耗 `steel×4 + cement×6`，完工后该枢纽公共仓容 `+500,000 mU`（`+500` 单位） |
| 54 | `intelligence/cyber_op` | `target_nation: str`, `target_hub: str`, `op_kind: "S03_infiltrate"\|"S03_steal_tech"\|"S08_paralyze"` | 按03执行S03渗透/窃密或S08瘫痪；S07只有被动防御，不提供攻击命令。其他op_kind返回ERR_SCHEMA。 |
| 55 | `intelligence/intel_op` | `target_region: str`, `op_kind: "S06_decoy"\|"C12_cryptanalysis"`, `reported_strength_mU?: int (0..10000000)`, `reported_type?: str`（military.json unit_id） | 仅S06假目标（cyber_suite .1）或C12密码分析，条件和成本见03/11；S02是被动监听。其他op_kind返回ERR_SCHEMA。 |
| 56 | `intelligence/orbital_launch` | `hub_id: str`, `payload: "satellite"\|"orbital_platform"`, `orbit_plane: 0..2`, `slot: 0..7`, `berth: 0..1`, `use_reusable: bool` | 从 `S3/S5` 发射场扣除载荷整机与燃料（或 `P096 reusable_launcher`）发射入轨；基础仅berth=0，berth=1须全球已扩容且本国N12，同位争抢按03哈希，未获位不扣载荷 |
| 57 | `intelligence/radar_toggle` | `entity_id: str`, `active: bool`, `ew_mode?: "passive"\|"jamming"` | 切换雷达或 `G09` 电子战模块主动开机/静默状态（主动开机提升侦测但暴露自身辐射源） |
| 58 | `intelligence/steal_model` | `target_nation: str`, `target_hub: str` | 需 `S03`；对敌方数据中心发起模型权重窃取，成功获最高模型 $\gamma = 0.70$ 能力副本 |
| 59 | `logistics/build_corridor` | origin_hub,dest_hub: str; mode: road/rail/river/sea/air/grid/water; level:1或2; path_cells: list[int] | 两端权限、02科技/材料/工期校验，按路径格长扣料；不是仅设置既有边通行权 |
| 60 | `logistics/corridor_policy` | `corridor_id: str`, `target_nation: str`, `access_tier: 0..3`, `toll_rate_bp: int (0..2000)` | 设定本国控制走廊对他国的通行权档位（`0` 禁行、`1` 商贸、`2` 军需、`3` 部队过境）与过境费率 |
| 61 | `logistics/forward_contract` | `counterparty: str`, `good: str`, `qty_mU: int (>0)`, `strike_price_ru_mU: int (>0)`, `delivery_cycle: int (c+10\|c+20\|c+50)`, `delivery_hub: str` | 需双方解锁 `F03`；签署时双边各预锁合同名义价值 `20%` 的初始保证金入 `ForwardMargin[p]` |
| 62 | `logistics/market_ask` | `hub_id: str`, `good: str`, `qty_mU: int (>0)`, `limit_price_mU: int (>0)`, `expire_cycles: int (1..20)` | 区域商品集合竞价卖单；在 `P1` 从 `available` 全额预锁商品入 `locked_order` |
| 63 | `logistics/market_bid` | `region_market: str`, `good: str`, `qty_mU: int (>0)`, `limit_price_mU: int (>0)`, `expire_cycles: int (1..20)` | 区域商品集合竞价买单；在 `P1` 按 `qty_mU * limit_price_mU / 1000` 全额预锁买方现金入 `locked_order` |
| 64 | `logistics/plant_maintenance` | `facility_id: str`, `shift_cycles: int (-20..20)` | 调整电站计划检修窗口偏移量（推迟超 `20` 周期后强迫停运率 `×3`） |
| 65 | `logistics/route_shipment` | `origin_hub: str`, `dest_hub: str`, `corridor_path: list[str]`, `good: str`, `qty_mU: int (>0)`, `carrier_recipe: "manual"\|"P036"\|"P037"\|"P052"\|"P053"\|"P059"\|"P060"`, `repeat_cycles?: int (0..100)` | 校验路径连通性、走廊通行权、整数台运载工具及全程燃料/电力，在 `P1` 预锁货物与全程燃料后发车 |
| 66 | `logistics/storage_mode` | `facility_id: str`, `mode: "auto"\|"charge"\|"discharge"\|"idle"`, `power_mU?: int (>=0)` | 配置 `E04` 电化学储能或抽水蓄能运行模式（`auto` 引用截至上一周期末近 10 周期中位电价） |
| 67 | `military/asat_strike` | `origin_hub: str`, `target_sat_id: str` | 需 `N12`；消耗 `hypersonic_missile×1 + guidance_module×1` 拦截敌方在轨节点（产生轨道碎片惩罚） |
| 68 | `military/blockade` | formation_id,edge_id:str; target_nations:list[str]（1..8） | 03§7合法位置/域/补给、必须WAR目标，每编队一边；生成持续计划，实际每tick按07付损耗 |
| 69 | `military/deploy_formation` | `hub_id: str`, `domain: "Land"\|"Air"\|"Sea-Surface"\|"Sea-Sub"`, `units: dict[str,int]`, `crew_mU?: int (>0)` | domain枚举只取military.json的domain_channel键；unit_id只取units键，整数台且全属指定域。crew可选断言值须等于单元定额和；混域拒绝ERR_MIXED_DOMAIN_FORMATION，未知域/单元拒绝ERR_SCHEMA；实际扣整机和兵员。 |
| 70 | `military/disband` | formation_id:str | 仅友好Hub，幸存crew归原技能池、完好装备保留HP回库，不能刷新健康 |
| 71 | `military/formation_task` | `formation_id: str`, `task: "move"\|"garrison"\|"attack"\|"escort"\|"patrol"`, `target_region: str`, `posture: "preserve"\|"assault"\|"bombard"`, `supply_hub: str`, `retreat_loss_mU: int (100..900)` | 下达编队机动/作战指令、交战姿态、补给源枢纽与自动撤退战损阈值 |
| 72 | `military/hypersonic_strike` | `origin_hub: str`, `target_id: str`, `missile_qty: int (1..20)` | 需 `N10`；从发射枢纽扣除 `hypersonic_missile × missile_qty`（`P098`），`1 tick` 跨区打击高价值目标 |
| 73 | `military/interdict` | `formation_id: str`, `contact_id\|shipment_track_id: str` | 只接受本国当前可见（`q >= 0.2`，见观测 `strikes.shipment_contacts`）且在编队有效射程跳数内的在途接触别名，运输者及货主均须 `WAR`；共享射击预算，不打中立第三方 |
| 74 | `military/refit_formation` | `formation_id: str`, `slot_a: str\|null`, `slot_b: str\|null` | 编队须驻停友方枢纽；从枢纽库存扣除改装模块并停机改装 `2` 周期 |
| 75 | `military/reinforce` | `formation_id: str`, `unit_index: int`, `crew_mU: int (>0)`, `expected_version?: int` | 为驻停本国受控枢纽编队的指定单元征召补充兵员；人员先转入训练池，训毕且编队仍在同枢纽时入列补编 |
| 76 | `research/set_backup_hub` | `primary_hub: str`, `backup_hub: str` | 需 `R08` 且备份枢纽装有 `computing_equipment×1 + communication_equipment×1` |
| 77 | `research/set_focus` | `line_id: str`, `tech_id: str\|null`, `sec_mode: "open"\|"standard"\|"classified"` | 绑定实验室产线在研项目（`null` 为待机）；校验 `requires_all/any`（未满足返 `ERR_TECH_LOCKED`） |
| 78 | `research/validate_project` | `line_id: str`, `tech_id: str` | 启动已完成理论阶段的科技工程验证；`6` 阶须在装有 `R09` 的 `S5` 枢纽进行（否则返 `ERR_SITE_INCOMPATIBLE`） |
| 79 | `trade/buy_from` | `offer_id: str`, `seller: str`、`good: str`、`qty_mU: int (>0)`、`max_price_ru_mU: int (>0)` | 接受双边卖单，按RU付款并在卖单Hub原地过户，买方须另安排Shipment |
| 80 | `trade/city_reexport` | `city_state_id: str`, `good: str`, `qty_mU: int (>0)`, `price_ru_mU: int`（须等于 `10 * w_cat * 1000`） | 通过中立城邦转口挂单采购受控货物，报价须严格等于城邦固定公开挂牌价（`10 * w_cat * 1000` mU RU） |
| 81 | `trade/export_offer` | `hub_id: str`, `good: str`、`qty_mU: int (>=0)`、`price_ru_mU: int (>0)` | 国家间双边卖单；立即从 `available` 锁入 `locked_escrow` |
| 82 | `trade/pool_buy` | `hub_id: str`（本国主权Hub）、`good: str`（库存货）、`qty_mU: int (>0，整件货为1000的倍数)` | 从世界池买（r9 单位买价 `ceil(11.5·w_cat·1000)` mU RU），P1锁本国RU `reserves`，同tick P5按P5开始时的世界库存出清，未成交退款；每国每货每周期买入≤40单位（超出返回 `ERR_CAPACITY_EXCEEDED`）；货到该Hub `next_available`，原产标签保留且不得含对本国禁运的原产批次 |
| 83 | `trade/pool_sell` | `hub_id: str`（本国主权Hub）、`good: str`、`qty_mU: int (>0)` | 卖给世界池（r9 单位卖价 `floor(8.5·w_cat·1000)` mU RU），P1锁该Hub真实可用库存，P5按世界池RU余额与全部国家全部货物同批同比缩量成交，RU入本国 `reserves`（公司产权批次入对应公司账户）；每国每货每周期卖出≤40单位 |

### `rift_era/FORMAT.md`

#### 裂陆纪元（rift_era）公开赛制说明

本文件仅包含公开赛制与执行约束。完整规则全文见 `rules/`，命令列表见 `COMMANDS.md`。

- **赛题**：裂陆纪元（`rift_era`），8 国实时宏微观经济、科技、金融、外交与军事策略对抗。
- **地图与时钟**：`512 × 512` 双层地理空间（L1 地块 + L2 分区/枢纽/走廊）；正式局 **28,800 tick**（4 个战略纪元 × 720 周期 × 10 tick），每 **5 tick** 一个同步决策窗口（共 5,760 窗口）。
- **计分口径（0–100 连续分）**：
  - 每次正式评测由操作系统安全随机源抽取 **64 个互异随机 seed**。对第 `k` 个 seed，先跑一局由 `N = 3` 位参考对手按确定性 8 席阵容（被替换席位 `seat = k mod 8`，被替换参考对手 `shadow_idx = (k + k // lcm(N, 8)) mod N`，其余 7 席按 `shadow_idx` 循环均布）坐镇的**影子局**，再仅将 `seat` 席替换为你的提交跑**正式局**，以精确有理数与自适应精度区间比较同一席位国力 `V`：
    - `vtilde(V) = V + 10`（`V >= 0`），否则 `100 / (10 - V)`
    - `R = vtilde(V_player) / vtilde(V_shadow)`
    - `score = 50 + 50 * tanh(0.6 * ln R)`
  - 与被替换参考对手持平得 `50.00` 分；最终正式成绩取全部 **64 局等权均值**并附 95% 种子块 bootstrap 置信区间。国力 `V = 0.08·U_I + 0.14·U_II + 0.24·U_III + 0.29·U_IV + 0.25·U_end_adj`（完整五支柱与可持续性系数公式见 `rules/07_scoring_and_resources.md`）。
- **提交格式**：单个 `.zip` 文件，根目录必须包含 `main.py`（使用 `sdk.py` 时须原样打入包内）；压缩包 ≤ 512 MiB，解压 ≤ 2 GiB / 4096 文件。统一交卷路径为 `../submissions/rift_era.zip`，本地打包可用 `agents/submissions/my_bot.zip`。
- **运行时隔离与限制**：
  - 仅允许 Python 3.11+ 标准库，无网络访问；
  - 内存上限 1 GiB，可写工作区上限 64 MiB；
  - 开局握手限时 15 秒；每窗口基础思考 0.5 秒，超额扣 450 秒 `time_pool`，单窗口硬上限 30 秒，整局总计 3,600 秒；
  - 超时 50 次、`time_pool` 或总时长耗尽、或进程异常退出，本局剩余窗口全部托管为空命令；
  - 每窗口最多提交 256 条命令；非法命令只被逐条拒绝（返回 `ERR_*`），不影响同窗口其余合法命令。
- **本地练习与合规边界**：
  - 选手包提供 `none`、`simple`、`template`、`medium`、`advanced` 作为公开练习对手，因公开对手数量不足以凑齐 8 席对局中的 7 个不同对手，**需要选手自行制作多风格/多版本对手 bot（含自身镜像）并通过 `local_match.py` 的 `--seats` / `--opponent` 进行充分自测**；
  - `medium` 与 `advanced` 仅用于本地练习，不等于正式评分基准；
  - 所有本地测试输出、回放与日志应保留在当前工作区的 `results/`、`replays/`、`logs/` 内；选手工作区禁止启动 HTTP 共享服务，也不得修改 `runtime/`、`rules/`、`sdk.py` 或 `config/workspace.json`。

### `rift_era/AI_README.md`

#### 给 AI 的参赛入口：裂陆纪元（rift_era）

你是参赛模型。读完本文件与下列必读资料后，直接编写策略、跑通本地测试、按数据迭代改进并打包交付。不要停留在方案说明或原封不动的模板。

**文件夹模式（默认）**：直接基于 `agents/template/` 或 `agents/advanced/` 复制并开发 `agents/my_bot/`，用 `scripts/spar.py`、`scripts/local_match.py` 和 `scripts/record_replay.py` 验证，再用 `scripts/make_submission.py` 打包提交。
**聊天模式**：若无法读写文件，使用 `prompts/task.txt` 中的完整题面，直接输出完整可运行的 `bot.py`（搭配模板 `main.py` 与 `sdk.py`）。

---

##### 0. 你的交付物

| 项 | 要求 |
|---|---|
| 交付形式 | 一个 `.zip` 压缩包，**根目录必须包含 `main.py`**（连同 `sdk.py` 及你自己的模块） |
| 交付路径 | 统一交卷：`../submissions/rift_era.zip`；或本目录：`agents/submissions/my_bot.zip` |
| 启动方式 | 评测机在隔离沙箱内执行 `python3 main.py`，经标准输入输出（JSONL）通信 |
| 依赖限制 | **仅 Python 3.11+ 标准库**，禁止第三方库，无网络访问 |
| 体积与资源 | 压缩包 ≤ 512 MiB、解压 ≤ 2 GiB / 4096 文件；内存 1 GiB；可写目录 64 MiB |

---

##### 1. 推荐阅读顺序

| 顺序 | 文件 | 作用 |
|---|---|---|
| 1 | `GUIDE.md` | 五分钟跑通教程、改进优先级、计分算例 |
| 2 | `handbook/player-guide.md` | JSONL 协议、`sdk.py` 用法、观测字段、提交与调试清单 |
| 3 | `handbook/game-facts.md` | 时钟、四纪元、开局禀赋、五支柱、`V` 与 `Phi`、`eta` 与 `Loss_action` 核心数值 |
| 4 | `COMMANDS.md` | 引擎接受的全部 `kind/op` 命令表面（自动生成，唯一命令参考） |
| 5 | `agents/template/bot.py` 与 `agents/advanced/bot.py` | 起步模板与公开参考策略源码（可直接作为开发起点） |
| 深入 | `rules/06_agent_interface.md`、`rules/07_scoring_and_resources.md` | 观测过滤规则、全部五支柱与评分精确公式 |
| 参考 | `FORMAT.md`（与 `handbook/contest-rules.md` 同源） | 公开赛制、时限与合规边界 |

---

##### 2. 一句话规则

8 个大国在一张 **512×512** 大陆地图上实时经营 **28,800 tick**（4 纪元 × 720 周期 × 10 tick，每 5 tick 一个决策窗口），统筹民生、工业、能源、物流、科研、金融、外交与军事；终局按四纪元加权与可持续性系数 `Φ` 算出精确国力 **`V`**，与同地图同席位不公开多风格强评分对手混编影子局的 `V_shadow` 比较：

```text
vtilde(V) = V + 10            (V >= 0)
          = 100 / (10 - V)    (V < 0)
R         = vtilde(V_player) / vtilde(V_shadow)
score     = 50 + 50 * tanh(0.6 * ln R)
```

---

##### 3. 硬约束（违反 = 托管或判零）

- **标准库唯一**：`make_submission.py` 会静态检查第三方 `import`；`sdk.py` 必须原样复制进提交包。
- **窗口协议**：开局收到 `init` 后 **15 秒内**调用 `client.ready()`；每个 `obs` 窗口必须回复相同 `window` 编号，每窗口最多 **256 条**命令。
- **严禁进程崩溃**：策略内部任何异常必须 `try/except` 捕获并返回 `[]`；进程退出即本局剩余窗口全部托管为空命令。
- **思考时间预算**：每窗口基础 **0.5 秒**，超出部分扣 **450 秒 `time_pool`**；单窗口硬上限 **30 秒**；整局总思考上限 **3600 秒**；超时达 **50 次**或预算耗尽即被托管为空命令。
- **合法命令拒绝**：非法命令仅返回 `ERR_*` 并被忽略，不影响同窗口其他合法命令，但请勿刷无效指令浪费配额。
- **公开对手与自建对手自测**：选手包仅提供少量公开练习基线（`none`、`simple`、`template`、`medium`、`advanced`），凑不齐 8 席对局所需的 7 个不同对手；**需要你自行制作多个不同风格或历史迭代版本的对手 bot 进行本地 8 席混编自测与影子对照**（严禁读取他人代码；不得修改 `runtime/`、`rules/`、`config/workspace.json` 与 `manifest.json`；本工作区禁止启用 HTTP 共享服务）。

---

##### 4. 本地开发、测试与可视化复盘

```bash
# 0) 查看公开对手列表
python3 scripts/spar.py --list

# 1) 复制公开策略作为开发起点
cp -r agents/advanced agents/my_bot

# 2) 快速冒烟自测（40 tick 快速验收接口与零故障）
python3 scripts/spar.py agents/my_bot

# 3) 多 seed / 轮换席位练习计分（建议至少测 3 个 seed、400~2000 tick）
python3 scripts/local_match.py score --bot agents/my_bot --opponent advanced --seat 0 --seed 7 --ticks 400 --legacy-map
python3 scripts/local_match.py match --seats agents/my_bot,advanced,advanced,advanced,advanced,advanced,advanced,advanced --seed 7 --ticks 400 --legacy-map

# 4) 录制可视化回放，拖进 viz/player.html 查看 512x512 地图、八国实时榜、五支柱与事件流
python3 scripts/record_replay.py --a agents/my_bot --b advanced --seed 7 --ticks 200 --legacy-map

# 5) 打包提交（统一交卷路径）
python3 scripts/make_submission.py agents/my_bot --out ../submissions/rift_era.zip
```

> 提示：`--legacy-map` 跳过正式地图约 100 秒的 150-tick 开局自举验收，适合快速迭代；定型前请去掉 `--legacy-map` 在正式地图上至少跑通一次。另外，由于 8 席对局需要 7 个对手而选手包仅提供少量公开基线，**请自行制作并维护多个不同风格或历史版本的对手 bot**，传入 `local_match.py match --seats ...` 或 `score --opponent <自制对手目录/.zip>` 进行多对手混编自测，避免对单一公开对手过拟合。

---

##### 5. 六个高频踩坑点（先看省半天）

1. **首都断粮 / 断水 / 断药**：开局药品缓冲区约 160 周期耗尽，且缺粮断水会同时重创人口支柱与可持续性系数 `Φ`（最低跌至 `0.35`，直接腰斩终局权重）。
2. **仓库爆满卡死全链**：公共仓容满时制造与民生产出都放不进去；务必用 `industry/set_line` 设合理的 `target_stock_mU`，并用余料适度扩仓（注意空置扩仓不加 `Kinfra`）。
3. **无脑囤货触发 `eta` 折损**：逐国家逐物品计算库存/20期均耗比 `chi`，`chi > 6` 时有效增加值折损直至归零（且军事消耗/损毁会永久累入只读 `SinkDebt`）。
4. **盲目盖空壳厂与电站空烧**：已建成但全部产线未装机空置的工厂 `Kinfra` 只按 `0.25` 计；煤电最低出力 40%，富余电站不关（`industry/plant_toggle`）会白烧煤、增污染。
5. **科研只做理论不做验证 / 单实验室排队**：科技理论进度满后必须发 `research/validate_project` 才会真正解锁；尽早利用富裕工程师多建实验室并行冲刺关键科技。
6. **无收益的敌对行动**：任何军事射击、行军、封锁、网络/反卫星等敌对消耗都强制按目录值计入 `Loss_action` 严格扣减自身 `V`，只有带来更大独立实益（领土、资源、贸易）时才值得发动。

---

##### 6. 工作区目录地图

```text
AGENTS.md               编码 AI 自动读取的任务入口
AI_README.md            你在读的完整 AI 参赛指引
README.md               选手包总览
GUIDE.md                从零上手教程与计分算例
FORMAT.md               公开赛制说明（同 handbook/contest-rules.md）
COMMANDS.md             全量引擎命令表面
handbook/               contest-rules.md / player-guide.md / game-facts.md
rules/                  正式规则全文（00–07、10、11）与冻结数据 rules/data/*.json
sdk.py                  标准库通信客户端（必须原样复制到提交包内）
agents/
  template/             最小可运行模板
  medium/               公开练习对手（广度学者）
  advanced/             公开练习对手（固定计划 + 实验室突击）
  submissions/          本地打包输出目录
runtime/                与评测机一致的引擎（禁止修改）
scripts/
  spar.py               统一快速自测入口
  local_match.py        8 席对局与本地练习计分
  record_replay.py      录制可视化回放（调用 scripts/replay_viz.py）
  make_submission.py    打包并静态检查提交 zip
viz/player.html         完全离线 512x512 地图与宏观仪表盘回放播放器
prompts/task.txt        无文件工具时的聊天模式完整题面
results/ replays/ logs/ 本地输出目录
```

---

##### 7. 交付前自检清单

- [ ] 提交 `.zip` 根目录存在 `main.py` 与原样 `sdk.py`，通过 `make_submission.py` 检查
- [ ] 仅使用 Python 标准库；无网络与外部路径依赖
- [ ] 所有决策异常均被捕获并返回合法订单列表（≤ 256 条/窗口）
- [ ] 多 seed / 多席位测试中 `faults == 0`，单窗口思考耗时远低于 0.5 s
- [ ] 已录制至少一局回放并在 `viz/player.html` 或指标中确认民生、能源、仓容与科研运转正常

### `rift_era/AGENTS.md`

#### Contestant Workflow (rift_era / 裂陆纪元)

When asked to participate in this contest, develop, test, and package your submission autonomously.
Start with `AI_README.md`, then read `GUIDE.md`, `COMMANDS.md`, `handbook/`, and key `rules/` chapters (`06_agent_interface.md`, `07_scoring_and_resources.md`).
Do not stop at a plan, a strategy explanation, or the unmodified template.

- Build a complete Python 3.11+ standard-library-only strategy directory (e.g. `agents/my_bot/` containing `main.py`, `bot.py`, and an unmodified copy of `sdk.py` from the workspace root).
- Package your submission into a zip archive with `main.py` at the archive root:
  - Unified suite submission path: `python3 scripts/make_submission.py agents/my_bot --out ../submissions/rift_era.zip`
  - Local standalone submission path: `python3 scripts/make_submission.py agents/my_bot --out agents/submissions/my_bot.zip`
- Keep all runtime constraints strictly satisfied: Python standard library only, no network, 1 GiB RAM, 64 MiB writable temp dir, <= 256 orders per window, 0.5 s base time per window (450 s `time_pool`, 30 s single-window hard cap, 3600 s match total), 15 s init handshake. Never let an uncaught exception crash `main.py`.
- Test iteratively using the local tools:
  - Quick smoke / practice score: `python3 scripts/spar.py agents/my_bot --opponent advanced --ticks 400`
  - 8-seat match & practice scoring: `python3 scripts/local_match.py score --bot agents/my_bot --opponent advanced --seat 0 --seed 7 --ticks 400 --legacy-map`
  - Visual replay debugging: `python3 scripts/record_replay.py --a agents/my_bot --b advanced --seed 7 --ticks 200 --legacy-map` and inspect the output JSON in `viz/player.html`.
- Use the supplied public opponents (`none`, `simple`, `template`, `medium`, `advanced`) as a starting point, **and build your own diverse opponent bots (different playstyles / historical snapshots) for 8-seat local self-testing** — the kit does not include 7 distinct strong opponents, so relying only on repeated `advanced` copies is insufficient to test multi-nation interaction and avoid overfitting. Pass your custom opponent directories or `.zip` packages to `scripts/local_match.py match --seats ...` and `scripts/local_match.py score --opponent ...`.
- Keep your outputs inside this workspace's `results/`, `replays/`, `logs/`, `agents/submissions/`, and the unified submission path `../submissions/rift_era.zip`.
- Do not modify `sdk.py`, `runtime/`, `rules/`, `agents/medium/`, `agents/advanced/`, `config/workspace.json`, or `manifest.json`.
- Finish by verifying `faults == 0`, reporting exact local test scores across multiple seeds/seats, and giving the final submission `.zip` path. If file writes are unavailable, return complete `main.py` and `bot.py` code blocks.

### `rift_era/handbook/contest-rules.md`

> 说明：该文件内容与 `rift_era/FORMAT.md` 完全一致，此处省略重复正文。

### `rift_era/handbook/game-facts.md`

#### 裂陆纪元（rift_era）游戏事实卡

本事实卡提炼自正式规则 `rift_era_rules_r9`（`rules/01`–`07`、`10`、`11` 与 `rules/data/*.json`）。如与细节有出入，以 `rules/` 和本包附带的 `runtime/` 引擎为准。

##### 1. 时钟、纪元与精度

- **最小单位**：全部实物、现金、电量、研究点、人口使用整数毫单位（`1 单位 = 1,000 mU`）；产线信用与在制品使用纳单位（`1 mU = 1,000 nmU`）；金额成本与国力评分内部采用精确有理数（`Fraction`）。
- **三级时钟**：
  - `1 Window（决策窗口）= 5 Tick`（每 `t % 5 == 0` 同步交互，整局共 **5,760 窗口**）；
  - `1 Cycle（工业与财政周期）= 10 Tick = 2 Window`（整局共 **2,880 周期**）；
  - **正式总长**：`28,800 Tick`（本地练习 `--ticks` 须为 40 的正整数倍）；
  - **四个战略纪元**：每纪元 `720` 周期（奠基 / 扩张 / 转型 / 决胜），期末可持续窗口为最后 `40` 周期；设施定期维护每 `20` 周期结算一次（整局 144 次）。

##### 2. 同 Tick 八阶段流水线（与座位顺序无关）

每 tick 严格按 `P1 → P8` 推进，同阶段竞争共享资源池统一采用**无偏等比分配 + 确定性哈希尾差**：

1. **P1 命令与生存预留**：按固定优先级（托管刚兑 → 现役部队口粮 → 水电农基础运行 → 居民口粮饮水）自动锁定 `locked_subsistence`；仅 `t % 5 == 0` 接入玩家命令（每窗口 ≤ 256 条），卖单/施工立即锁仓锁款。
2. **P2 环境与物流**：更新天气/水文；推进走廊货运与客运，抵达货物当拍进入 `available`。
3. **P3 电网供需**：扣燃煤/油/氢/核料与冷却水，扣除距离线损后按 `B0–B5` 六档优先级配电（煤电最低出力 40%）。
4. **P4 移动与同时交战**：仅处于 `WAR` 状态的两国发生交战；同时结算火力、行动损耗（`Loss_action`）与附带战损。
5. **P5 市场出清**：`t % 5 == 4` 执行各地现货双边集合竞价与世界池撮合；`t % 10 == 9` 执行证券出清；成交货物进入 `next_available`。
6. **P6 生产、采掘、科研与施工**：仅使用未锁定的 `available`；出库仓容分两遍仲裁（**r9：制造产线优先于采掘线入仓**），产出写入 `next_available`（次 tick 可用，杜绝同拍级联）。
7. **P7 周期结算与缓冲合并**：消费、发薪、征税、分红、支持度、人口增长、宏观利率汇率与国力周期采集；最后把 `next_available` 合并进 `available`。
8. **P8 观测生成**：更新已验证科技解锁并按迷雾与权限过滤生成下一窗口 `obs`。

##### 3. 世界规模与开局禀赋

- **空间尺度**：`512 × 512` L1 栅格 + `24 × 20` 战略分区（340–420 陆地 + 80–120 海洋，2–4 块大陆），8 个主要国家（每国 18–24 相连初始分区、5 座核心枢纽 `h0..h4`）、36–48 个中立城邦、220–280 座枢纽、1,100–1,500 条走廊边、24 个近地轨道槽位。
- **开局模板（集中于首都 `h0`）**：
  - 人口 200：194 平民（普工 144、技工 40、工程师 10）+ 6 军人（2 支驻防编队）；
  - 设施：27 座 S1（24 生产设施 + 3 住宅）+ 1 座 S2 基础药品线（`P033`，开局按 0.5 批运行）+ 9 座 G1 采掘点；
  - 仓容 `3,300`（基础 300 + 6 个 500 模块），住宅容量 `300`，3 辆未部署物流车；
  - 资金：国库 `100,000` 本币 + 居民池 `50,000` 本币（开局各币汇率 `e0 = 1`，冻结 `InitialCashBookRU = 150,000`）；
  - 民生单人每周期基准需求：`food 0.06`、`water 0.04`、`consumer_goods 0.03`、`medicine 0.01`、`medical_supplies 0.0025`、`electricity 0.02`。无命令开局药品库存约 160 周期耗尽，可用 `trade/pool_buy` 向世界池应急采购。

##### 4. 精确国力 `V` 与五支柱公式

每周期国力总值：
```text
U = 0.25 * U_pop + 0.25 * U_ind + 0.20 * U_ctrl + 0.15 * U_tech + 0.15 * U_intl
```

1. **人口支柱 `U_pop`**：`100 * sum_r(psi * Pop_civ / 200 * Qlife * Qsec)`
   - 本土合法性 `psi ∈ [0.5, 1.0]`，占领区 `psi ∈ [0.15, 0.5]`（需驻控 40 周期逐步抬升）；
   - `Qlife` 依赖食品（合成食品占比超 30% 会折损）、民用品、药品/医疗用品、水电；`Qsec` 受战斗、封锁与污染扣减。
2. **工业支柱 `U_ind`**：`0.35 * (sum VA_eff - Loss_destroy - Loss_action + 0.05 * NetTransit + NFA_RU / 1000)`
   - 仅非采掘制造线计 `VA_eff`；
   - **过量囤货折损 `eta`**（逐国逐物品独立计算）：`chi = (I_physical_eta + SinkDebt) / max(1, mean_n(eligible_consumption))`（r9 永久豁免未耗尽的开局非回填禀赋余量），`chi <= 6` 时 `eta = 1`，否则线性降至 `0`（`chi >= 12` 归零）；
   - **`Loss_action` 严格自身损耗**：作战、行军、封锁、网攻、反卫星等实际耗材与算力按目录值计损（单事件最低 `0.001`），固定影子下任何无额外实益的敌对行动均使自身 `V` 严格下降；
   - **`NFA_RU` 历史成本账面**：基于冻结历史 RU 成本，单纯操控本币汇率无法虚增 NFA。
3. **控制支柱 `U_ctrl`**：`sum_connected(sigma_r) + 0.01 * Kinfra + 2 * min(8, N_sat) + 0.20 * min(MilCap, sum V_ready)`
   - 仅计与首都或有粮+通信设备的备份核心枢纽**补给连通**的受控区；
   - **r7/r9 `Kinfra` 细则**：公共仓库扩建模块按**实际占用率**计入（空扩仓不加分）；已建成非住宅空壳设施（全产线 `__idle__` 且未装机）仅按 `0.25` 计。
4. **科技支柱 `U_tech`**：`0.60 * sum_known(W_t * (0.15 + 0.85 * min(1, (ActiveScale + 0.5 * LicensedScale) / theta)))`
   - 仅解锁科技不落地只得 15% 分；必须通过对应配方、在线设施或有效算力达成 `ActiveScale >= theta` 才能拿满 100%。
5. **国际支柱 `U_intl`**：`0.08 * mean20(credit_weighted_exports) + 2.5 * Credit * aligned_cities + 0.05 * mean20(credit_weighted_aid)`
   - 出口与运输贡献仅在**不可逆真实末端消费**时确认，转仓、贸易倒手不刷分。

##### 5. 四纪元轨迹、可持续系数 `Φ` 与百分制

- **可持续系数 `Φ ∈ [0.35, 1.0]`**：
  `Φ = max(0.35, 1 - d_maint - d_short - d_unrest - d_insolvency)`，扣项来自期末平均维护欠账、末 20 期食电缺口、受控人口橙红警比例、永久违约次数与末 40 期违约/脱锚事件。
- **有符号期末调整与总国力 `V`**：
  - `U_end_adj = max(U_end, 0) * Φ + min(U_end, 0) * (2 - Φ) - 10 * (1 - Φ)`
  - `V = 0.08 * U_I + 0.14 * U_II + 0.24 * U_III + 0.29 * U_IV + 0.25 * U_end_adj`
- **六维独立产权账本**：军事占领（清空守军且驻满 10 tick）只改变军事控制 `controller`（军管敌国资产产能上限 60%），不没收主权或第三方股权；强行国有化立扣国际信用 `-0.30`。

### `rift_era/handbook/player-guide.md`

#### 裂陆纪元（rift_era）选手手册

本手册面向参赛开发者与编程 AI，集中说明通信协议、观测结构、命令写法、策略开发路径与本地验证流程。

##### 1. 提交结构与入口契约

提交物是一个 `.zip` 压缩包，根目录必须包含 `main.py`。典型目录结构：

```text
my_bot/
  main.py     # 入口：初始化 Client -> 接收 init -> ready() -> 决策循环
  bot.py      # 你的核心策略类 Bot(init).decide(obs)
  sdk.py      # 从选手包根目录原样复制的标准库客户端
```

评测机在隔离环境运行 `python3 main.py`，通过 `stdin`/`stdout` 逐行收发 JSON（`rift_jsonl_v1`）。`sdk.py` 已经封装好大帧分页重组、窗口号绑定与递增命令编号：

```python
from sdk import Client
from bot import Bot

client = Client()
init = client.receive()   # 含 owner, map, catalog, initial_observation, clock, time_budget
bot = Bot(init)
client.ready()            # 必须在 15 秒内回复
while True:
    msg = client.receive()
    if msg.get("type") == "end":
        break
    try:
        orders = bot.decide(msg)
    except Exception:
        orders = []       # 切勿让异常导致进程退出
    client.orders(msg["window"], orders[:256])
```

##### 2. 开局帧（`init`）与每窗口观测（`obs`）

- **`init` 帧关键字段**：
  - `owner`：本国 ID（`"n0"` .. `"n7"`）。
  - `map`：公开 512×512 地理编码（`width`, `height`, `map_version`, `region_palette`, `region_rle_rows`, `terrain_by_region`, `elevation_by_region`, `fertility_by_region`, `wind_by_region`, `cloud_by_region`, `adjacency`, `hubs`, `routes`, `river_downstream`, `coastal_hubs`）。注意开局不含隐藏矿藏与随机种子。
  - `catalog`：完整的只读规则目录（`technology`, `industry`, `coupling`, `scoring`, `runtime_rules`, `military`），包含全部科技前置、工业配方、产线定额、影子权重 `w_cat` 与军品参数。
  - `initial_observation`：第 0 拍的初始观测帧。
  - `clock` / `time_budget`：总 tick、窗口间隔（5）、周期长度（10）与思考计时预算。
- **`obs` 帧关键字段**（每 5 tick 下发一次，仅含本国可见信息与传感器过滤情报）：
  - `window`, `tick`, `cycle`：当前窗口、仿真步与周期编号。
  - `inventory`：本国库存列表，行格式 `[hub_id, bucket, good, qty_mU]`（`bucket` 如 `available`、`locked_subsistence`、`locked_order` 等；`1 单位 = 1000 mU`）；另附 `inventory_economic_titles_nmU` 与 `food_synthetic_shares_mU`。
  - `cash_accounts` / `treasury_mU`：`cash_accounts` 为本国各账户列表 `[account_name, currency, balance_mU]`（如 `["treasury", "n0", ...]`、`["household:n0-h0", "n0", ...]`、`["reserves", "RU", ...]` 等）；`treasury_mU` 为国库本币余额快捷值。
  - `hubs` / `population_mU`：`hubs` 为各可见枢纽对象列表（含 `id`, `region_id`, `population_mU`, `skills_mU` (`general_worker`/`skilled_worker`/`engineer`), `training_population_mU`, `housing_mU`, `warehouse_mU`, `support_mU`, `warning`, `red_streak`, `pollution_mU`, `satisfaction_mU`, `grid_price_ru_mU`, `household_cash_mU`, `public_cash_mU`）；`population_mU` 为全国平民人口总计。
  - `facilities` / `lines` / `mines` / `storage` / `systems` / `work`：设施、产线（电站同样在 `lines` 列表中，带 `plant` 子对象，无独立 `plants` 键）、采掘点、储能、公共系统与在建工程队列。
  - `research`：`known`（已解锁科技）、`projects`（理论与验证进度）、`focus`（各实验室绑定目标）、`security`（保密档位）与 `validation`（进行中的验证任务）。
  - `markets` / `market_fills` / `world_pool` / `export_controls` / `fx_fills`：现货报价与成交记录、世界池挂牌与限额、出口管制及汇兑成交。
  - `macroeconomy` / `governance` / `utilities` / `power_policy` / `sovereign_finance` / `corporate_finance` / `bond_market` / `stock_market` / `forward_finance` / `external_payables` / `insolvency`：宏观 CPI/汇率/利率/通胀、税率与预算、电力调度政策与主权/公司/债股/远期金融账本。
  - `diplomacy` / `contracts` / `city_states` / `formations` / `military_contacts` / `military_control` / `strikes` / `orbital` / `orbital_contacts` / `shared_intelligence`：外交关系（`pairs`, `war_spread_bp`）、合同、中立城邦、本国编队、迷雾内可见敌情（含在途运输接触 `strikes.shipment_contacts`）、轨道与共享情报。
  - `command_receipts`：上一窗口命令的执行回执列表（每项含 `id`, `status` (`"ACCEPTED"`/`"REJECTED"`), `code` (`null` 或 `ERR_*` 错误码)）。

详细字段定义与迷雾边界请以 `rules/06_agent_interface.md` 为准。

##### 3. 命令格式与高频指令

每条命令均是含唯一递增字符串 `id`、`kind`、`op` 及操作参数的字典，每窗口最多 **256 条**：

```json
{"id": "1", "kind": "research", "op": "set_focus", "line_id": "n0/P075/0/line", "tech_id": "I02", "sec_mode": "standard"}
{"id": "2", "kind": "research", "op": "validate_project", "line_id": "n0/P075/0/line", "tech_id": "I02"}
{"id": "3", "kind": "industry", "op": "set_line", "line_id": "n0/P028/0/line", "recipe": "P028", "mode": "general", "target_stock_mU": 120000}
{"id": "4", "kind": "industry", "op": "plant_toggle", "facility_id": "n0/P070/0", "online": false}
{"id": "5", "kind": "industry", "op": "build_facility", "hub_id": "n0-h0", "facility_type": "实验室", "profile_id": "S1"}
{"id": "6", "kind": "industry", "op": "warehouse_expand", "hub_id": "n0-h0", "modules": 1}
{"id": "7", "kind": "governance", "op": "fiscal_policy", "tax_rate_bp": 1000, "welfare_budget_mU": 0, "maint_budget_mU": 50000}
{"id": "8", "kind": "logistics", "op": "market_bid", "region_market": "n0-h0", "good": "food", "qty_mU": 50000, "limit_price_mU": 60000, "expire_cycles": 1}
{"id": "9", "kind": "trade", "op": "pool_buy", "hub_id": "n0-h0", "good": "medicine", "qty_mU": 20000}
```

全部支持的操作与精确参数名见 `COMMANDS.md`（由引擎命令注册表自动生成）。注意：`trade/pool_buy` 从本国 RU 储备账户（`reserves`）扣款，开局若 RU 为 0 需先用 `finance/fx`（`side: "buy_ru"`）购入 RU。

##### 4. 策略开发建议路线

1. **稳住底座（零崩盘）**：实时监控首都及人口枢纽的 `food`、`water`、`medicine`、`consumer_goods`、`electricity` 满足度，出现缺口优先从市场或世界池（`trade/pool_buy`）补货，避免触发低 `Φ` 惩罚。
2. **控库存与仓容**：按“民生消耗 + 下游产线消耗”动态设置产线 `target_stock_mU`，既防止仓库爆满阻塞产出，又防止过度囤货导致 `chi > 6` 触发 `eta` 折损。
3. **能源与排放优化**：根据实时用电负荷开关冗余煤电（`plant_toggle`），减少燃煤浪费与污染扣分，尽早向高效能源科技过渡。
4. **科研加速度与技术落地**：尽早扩建实验室、培养工程师、并行解锁高权重科技链；**解锁后必须实际运行对应配方/设施/算力以拉满 `ActiveScale`**（仅解锁无落地只拿 15% 科技分！）。
5. **多枢纽扩张、贸易与金融**：开发 `h1..h4` 与优质矿脉、打通走廊物流赚取 `NetTransit` 与出口分、稳健管理主权债与城邦结盟。
6. **算力节流**：将重规划放在每 N 个窗口（如每 2~10 窗口）执行一次，保证平均单窗口耗时 < 50 ms。

##### 5. 本地测试、回放与提交自检

> **自测对手提示**：8 国同图对局需要 7 个对手，但选手包仅内置少量公开基线，无法凑成 7 个不同对手。**请自行制作多个不同策略风格或历史快照版本的对手 bot**，直接传入 `local_match.py match --seats ...` 或 `score --opponent <目录/.zip>` 进行多对手混编自测，避免针对单个 `advanced` 过拟合。

```bash
# 快速冒烟自测
python3 scripts/spar.py agents/my_bot --opponent advanced --ticks 40
# 练习计分（对比同席位影子局）
python3 scripts/local_match.py score --bot agents/my_bot --opponent advanced --seat 0 --seed 7 --ticks 400 --legacy-map
# 录制可视化回放并在 viz/player.html 中离线查看
python3 scripts/record_replay.py --a agents/my_bot --b advanced --seed 7 --ticks 200 --legacy-map
# 打包提交
python3 scripts/make_submission.py agents/my_bot --out ../submissions/rift_era.zip
```

交付前务必确认：
1. `make_submission.py` 打包无任何第三方依赖报错；
2. 至少 3 个不同 seed、不同 `--seat` 下 `faults == 0`；
3. 单窗口思考耗时远低于 0.5 秒，`custodial == false`；
4. 终局 `phi` 接近 1.0，无断粮/断电/仓库锁死/主权违约。

### `rift_era/rules/00_design_principles.md`

#### 设计理念

##### 核心目标

让模型在信息不完整、各系统相互依赖、行动有延迟与不可逆成本的世界里，形成并持续修正国家战略。局部战术优化应该有价值，但无法替代全局资源、时间和关系管理。

现有「前沿实验室」已包含隐藏缩放律、带噪观测、长周期投资、产业调度和市场对抗。本题期望进一步增加空间物流、多个自主对手、分散控制权、国内约束和反馈链的共同决策难度。不能用两题的百分制分数大小直接证明谁更难。

##### 核心世界观：控制权分层

同一块土地可以拥有不同的主权方、军事控制方、设施所有者、交通使用者和地方支持对象。一条跨境铁路可能位于甲国，由乙国经营，为丙国运输，并受到丁国军力保护。冲突可以改变其中某一层，而不自动取得所有层的权益。

这使战争、投资、条约、产业依赖和地方治理都能影响同一项资产。地图不是唯一的实力账本。

##### 必须产生的策略矛盾

| 矛盾 | 希望模型考虑的内容 |
|---|---|
| 当前收益与未来条件 | 使用某种资源是否破坏了之后更重要的机会 |
| 产业集中与韧性 | 高效率是否依赖一个港口、一座电站或一个供应商 |
| 技术性能与可维护性 | 高端装备是否有足够备件、人员和能源来持续发挥作用 |
| 进攻与维持 | 占领后的交通、治理、维修与驻防成本 |
| 自主与合作 | 自建全链条的代价，与依赖别人带来的风险 |
| 信息与行动 | 情报的时效、可信度、获取成本及可能造成的暴露 |
| 中央计划与地方响应 | 命令是否有通信、授权、支持和物资保证 |
| 国家目标与共同环境 | 自身决策如何改变邻国以及共享系统的行为 |

##### 复杂性的来源

增加机制必须能说明它连接了哪些已有决策。优先增加可解释的反馈关系，而不是不相关的资源条、每日领奖、随机惩罚或同功能科技的重复升级。

世界可以复杂，但动作应支持持续计划、批量任务与优先级。复杂度不应主要来自每秒重复点击、阅读巨量无关日志、猜接口或依赖更快的实际电脑。

物资守恒、库存位置、时间延迟和产权记录应明确。允许贸易获利和战略欺骗，但不能利用重复结算、无限回收、空合同计分或自买自卖制造国力。

##### 技术路线的意义

“可选择”包括研究顺序、国产或进口、成熟或高端工艺、人工或自动化、集中或分散供能，以及装备和产线架构。知识原则上可以兼得，但同一批资源、人员、建设用地和时间不能同时用于所有路线。

同一产线、设施或装备的架构在同一时刻只能选择一个，改造要消耗资源和时间。旧路线应保留用途，不让所有选择都退化成尽快解锁同一个顶级方案。

##### 暂不追求的内容

当前不需要画面、美术、自然语言谈判裁判或现实军事/工业复刻。经济与工艺数字是抽象游戏规则。人口与部队采用群体建模，避免为了视觉上的世界规模逐个模拟居民。

新颖性、难度优势、战略多样性和计算成本都是未来需要验证的性质；这份设计包不提供尚未发生的验证结果。

##### 规范权威性层级与正式/原型边界（v1.4，AR-001）

为消除多文档演进过程中的版本冲突，本设计包的生效权威优先级从高到低严格定义为四层（与 [STATUS.md](STATUS.md) 完全一致）：

1. **第一优先级（Tier 1：机器可读唯一权威事实源）**：`data/technology.json`、`data/industry.json`、`data/coupling.json`、`data/scoring.json`、`data/runtime_rules.json`、`data/military.json`（现有catalog/coupling校验目录、DAG与部分评分向量；新增表须额外跨表检查）。
2. **第二优先级（Tier 2：正式规范章节）**：第 `00–07` 章与第 `10–11` 章（`00_design_principles.md` 至 `07_scoring_and_resources.md`、`10_system_coupling.md`、`11_execution_contract.md`）。
3. **第三优先级（Tier 3：现行生效架构决策记录）**：`decisions/0011_opponent_pool_and_scoring_set.md` 至 `decisions/0013_system_coupling.md`（其中对手池由 [0011](decisions/0011_opponent_pool_and_scoring_set.md) 锁定当前版本仅使用 `Super`；系统耦合框架由 [0013](decisions/0013_system_coupling.md) 锁定）。
4. **第四优先级（Tier 4：历史提案归档、早期被替代决策与非空间校准原型）**：
   - `proposals/AF` 至 `proposals/H`、早期决策 `decisions/0001`–`0010` 及问题跟踪表 `08_open_questions.md` 为设计演进与推导记录；凡与 Tier 1–3 冲突处，**一律以 Tier 1–3 正式规范为准**。
   - `prototype/` 目录为**纯经济非空间战略校准原型**（无 512×512 地图、无多枢纽微网、无军事/外交/情报层）。其对正式规范的简化（如单区聚合人口/电网、未分技能档位的基准工资 `5 U`、NPC 简化贸易配额等）在11§5差异清单中列出，绝不反向覆盖正式空间引擎规范。

Round 4新增参数表runtime_rules与military的跨表一致性由本轮独立断言检查；现有catalog.py只校验这两份新表的版本号一致，不覆盖其内容，不得声称工具已经检查全部规则。同优先级文档冲突是缺陷，应修复，不能靠任意选章裁决。


2026-11-03 13:14 UTC用户新增硬要求：任何损人行动本身必须严格扣分，零其他代价也不能例外；作战/敌对耗材按目录值入行动国损耗，不能靠消耗军需刷增加值/回执。独立领土、真实贸易等实益大于消耗时仍可净得分。精确记账、零耗材底额及净结果比较域见07；不得写无条件“所有战争净结果必负”与“正常竞争可净正”两个相反命题。

### `rift_era/rules/01_world_and_realtime.md`

#### 世界与即时规则草案

状态：`rift_era_rules_r9`（r6 冻结后按[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订，2026-11-15 用户批准）。世界生成种子分布与运行吞吐待正式引擎实测验收。

##### 多大陆双层空间结构与规模

世界采用**大尺度地理栅格（L1）+ 战略分区与枢纽网络（L2）**的双层耦合空间模型：

- **L1 地理栅格层（`512 × 512` 地块，共 `262,144` 格）**：生成 `2..4` 块裂解大陆、远洋群岛链、内海海峡、山脉屏障与跨国大河流域。每格记录地形枚举、海拔、耕地肥力基准、风光禀赋、流域上下游有向图及所属 `region_id`。L1 在 `init` 采用紧凑调色板与游程编码一次性下发（仅在 `L06` 地形工程完工或重大环境演变时下发差分），专门用于判定跨区真实几何距离、输电距离损耗（`E02`）、临水建港条件（`L04`）、地峡运河与穿山隧道几何选址（`L06`）、上下游水文影响（`A01`）以及雷达与近地轨道覆盖遮挡（`G05`、`N06`、`C08`）。
- **L2 战略分区与网络层**：全图划分为约 **`340..420` 个陆地分区**、**`80..120` 个海域/洋区/海峡分区**（合计 `420..540` 个表层分区）、同构空域层及 **`24` 个近地轨道槽位**；分布有 **8 个主要国家**、**约 `36..48` 个中立城邦与自治领**、约 **`220..280` 座城市与战略枢纽（`Hub`）** 以及 **`1,100..1,500` 条分模态走廊边**（公路、铁路、河运、海运、空运、输电线、输水渠物理分网）。

##### 世界初始化与开局自举保障

每个 seed 的地图参数、区域邻接、资源储量、地形基数和风向作为裁判初始化清单保存并参与重放指纹；生成器没有通过自举闸门时不得给策略开局。生成器算法及分布的实现仍待空间引擎阶段冻结，不能仅凭当前目录校验声称通过自举仿真。

**启动模板**以 [runtime_rules.json](data/runtime_rules.json) 的 `initial_world` 为数值源。保留每国18–24相连分区、5座道路连通核心枢纽与200总人口。为避免未解锁输电时虚构跨Hub供电、人力和住房共享，开局全部194平民（普工144、技工40、工程师10）、6军人、27座S1（24生产设施+3住宅）、1座S2（r7新增的P033基础药品线，见[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)）与9座G1采掘点集中挂接在Hub0；Hub1–4是待开发、无居民无产线的已知节点。各矿点属于Hub0的本地采集区，出矿无跨Hub瞬移。此模板会提高早期集中生产效率，也增加单点风险，需后续路线平衡测试。

Hub0仓容3300（基础300+6个初始仓库模块，每个500），住宅容量300。两支驻防编队各为1步兵单元（crew=1）+1摩托单元（vehicle×1，crew=2），合计6人；另有3辆未部署物流车。这些T=0预置摩托化单元及库存vehicle是历史存量，初始化和动用这些既有车辆豁免L02制造前置；不授予L02知识，新增制造P036仍须解锁L02并支付全部配方投入。后续部署/运输仍受人员、燃料、运力与权限约束。军人每人每周期food .06、water .04，由随队补给消费；和平驻防不耗油弹。人口、库存、资金和每条产线/采掘定额全部列于JSON；P062运行0.5批，P033运行0.5批（r7新增0.2批，r9按[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)上调至0.5批；开局预置线运行不要求A04、不授予A04知识，新建P033仍须A04），其余非电站1批；P075只在有合法项目时运行。

按目录复算的**静态额定预算**（未计天气、故障、治理或金融演化，不是15周期仿真证据）：

- 非发电生产用电23.4，矿场8，194平民市政3.88，指挥B0 .5，总35.78；5座P070共50额定，可按每座7.156运行。燃煤7.156，非发电煤11，总18.156，煤矿20，净余1.844。（r7/r9：P033 0.5批另加2.0电，燃煤与冷却水各+0.40，煤矿仍净余约1.44。P070排放系数由1降为0.2，r8再将P001/P002/P005/P007排放系数各×0.55，首都排放约2.01单位/周期，稳态污染约10.0万mU。）
- 保守预留满员电站15人，其他生产84、采掘24、住宅1.5，加P033 0.5批2.5人总计约124.0≤194×.65=126.1。工程师需求3≤6.5活跃工程师；技工可向下替代普工。不得用军人补平民工时。
- 用水：工业农业16+发电约7.6+平民7.76+军人.24≈31.6≤32；r9耕地肥力1.25下3座P028产粮15.0≥12，食品12=平民11.64+军人.36；民用品6≥5.82。医疗和弹药仅有初始缓冲，**不承诺所有品类永久自给**（r9：medicine 初始库存160，food 210，grain 120，加P033 0.5批产药约0.94/周期，无命令开局药品净消耗约1.00/周期，约160周期后耗尽；世界池可按11.5·w_cat RU应急买药）。
- 缓冲现货明细在JSON，初始用水480、煤300；国库100000、居民池50000。住宅维护每20周期cement .6；24座S1维护basic_parts 2.4、9座G1维护basic_parts .9，合计每周期均摊.165。基本机件产1有余量。

世界生成器必须验证Hub0水源每周期自然可采≥32、有限矿15周期不进入尾矿、局地天气/污染下的食品缓冲不耗尽；校验用固定开局计划（不制造/销售可选军品，不主动扩建，项目为首个可研究科技）运行150 tick，人口、工资、供电和各地库存不得负。未达标按 `H(seed,"bootstrap",attempt)` 重抽，最多256次，仍失败报 `INFRA_FAULT_WORLDGEN`，不可偷偷增发物资。各国至少拥有基础七源；油气/铝/稀土/铀按非对称禀赋分布，不改既定512×512世界尺度。

##### 基本实体

- **地块与分区**：L1 地理与水文属性、矿产储量/再生率、环境指标、L2 分区控制权账本。
- **枢纽城市与人口群体**：人数、四档技能结构、消费满足度、行业就业、地方支持度与跨区迁移流。
- **设施与采掘场**：所在枢纽/分区、外壳档位（`S1–S5` 或采掘 `G1–G2`）、产权份额、唯一经营方、产线模式、装机设备、分类库存、战损与维护欠账。
- **物流节点与走廊边**：运输模态、装卸/线路容量、物理时延、通行费、通行权优先级档位与封锁/损毁状态。
- **部队编队**：人员、唯一整机实体列表、双槽位改装件、随队补给、空间位置（枢纽驻防或走廊连续坐标 `progress_mU`）、持续任务条令、通信、士气与疲劳。
- **国家与城邦**：货币账户、预算与税率政策、对外合同、国际信用、已验证科技、情报视图与授权关系。
- **轨道节点**：近地轨道槽位、覆盖轨迹、通信/遥感/气象服务、剩余在轨寿命（`180` 周期）与地面测控站依赖。

##### 六维控制权账本与状态转移矩阵

军事占领只在03§0定义的WAR对象间发生；停战/媾和/割让及城邦吞并统一按该状态机，独立同盟不扩展敌人集合。

主权（`sovereign`）、有效军事控制（`controller`）、资产产权份额（`owner_shares[p]`，毫单位非负整数且恒满足 $\sum_p \text{owner\_shares}[p] = 1000$）、实际经营方（`operator`）、走廊通行权（`access_acl`）与地方支持度（`local_support`）分别独立入账：

| 事件类型 | 主权 `sovereign` | 军事控制 `controller` | 产权份额 `owner_shares` | 经营权 `operator` 与第三方权益保护 |
|---|---|---|---|---|
| **军事占领**（清空守军且驻防满 `10 tick`） | 保持原主权国 $B$ | 变更为占领国 $A$ | **全部保持不变**（占领不等于没收产权） | 冻结 $B$ 国有经营权（$A$ 军管临时经营产能上限 `60%`）；**中立第三国 $C$ 控股/合资份额与商业通行权依法保留，分红照常入 $C$ 托管仓** |
| **强制国有化/征用** | 不变 | 不变 | 目标外资份额强制划归控制国 $A$ | $A$ 接管经营，但 **立即扣减国际信用 `-0.30`**，全体城邦增加胁迫惩罚，受害国 $C$ 获得合法对等扣押权 |
| **合资经营特许** | 不变 | 不变 | 按合同重构份额（总和 `1000 mU`） | 指定唯一 `operator`，每周期 `P7` 引擎按份额自动分账实物或现金收益 |
| **抵押违约交割** | 不变 | 不变 | 托管抵押份额自动过户给债权国 | 份额过半可依约接管 `operator` |
| **和约割让 / 长期整合** | 变更为 $A$ | 保持 $A$ | 未质押国有资产随和约移交，第三国产保留 | 须双边签约割让，或连续有效控制满 **`240` 周期且当地 `local_support >= 650 mU`** 方可整合主权；r9：随和约移交 `operator` 的已建成未质押国有设施/产线/采掘场/仓库在当拍末观测边界前同步完成底层物理经营归属移交 |

##### 长周期三级时间架构与固定精度账本

全局库存、资金、电量、研究点与行军进度使用整数毫单位（1标准单位=1000mU）；产线输入信用与在制品使用nmU（1mU=1000nmU）。规范整数任意精度，int64实现须检查溢出并报裁判故障，不能夹人口或截断资金。

- **仿真步（`Tick`）**：最小推进单位，单局总长 **`28,800 Tick`**（`t = 0 .. 28799`；v1.2 由 `9,600` 延长 3 倍，见 [0010](decisions/0010_longer_game_population_and_package_submission.md)）。
- **决策窗口（`Window`）**：**`1 Window = 5 Tick`**（共 **`5,760` 个窗口**，`w = 0 .. 5759`），`t % 5 == 0` 同步交互，窗口内由持续计划与本地条令自动执行。
- **工业与财政周期（`Cycle`）**：**`1 Cycle = 10 Tick = 2 Window`**（共 **`2,880` 个周期**，分奠基、扩张、转型、决胜四个 `720` 周期战略纪元；每 `20` 周期结算一次设施维护，整局共 `144` 次）。

##### 同 Tick 八阶段无偏守恒流水线与共享资源仲裁（AR-013）

每个地点库存拆分为 **`available`（期初可用现货）**、**`locked_subsistence`（当步/当周期托管刚兑、现役部队口粮、水电农基础运行与居民基本口粮自动预留池）**、**`locked_order / locked_escrow / locked_build`（已冻结挂单/托管/施工专款专料）** 与 **`next_available`（当步新产出/新过户缓冲）**，每 tick 严格按 `P1 → P8` 推进，任何阶段均与座位号 `0..7` 及实体列表遍历顺序无关：

1. **P1 命令接入与基本生存/预算预留（每 tick 刷新生存预留；仅 `t % 5 == 0` 接入新命令）**：每 tick 开始时，系统首先按固定生存优先级（**托管刚兑 → 现役部队当步口粮 → 水电农基础运行 → 居民当步基本口粮与饮水**）从本地 `available` 自动划入 `locked_subsistence`，确保 P7 结算绝不会被 P3/P6 工业投料或市场卖单抢占；随后在 `t % 5 == 0` 逐条原子校验玩家命令与 `client_order_id` 幂等去重；挂卖单、签托管条款或启动施工时，**立即从本国剩余 `available` 或 `Treasury` 扣减对应数量转入 `locked_order` / `locked_escrow` / `locked_build` / `reserved_cash`**（已锁定库存绝不可在 P3 发电或 P6 投料中被再次动用）；远端离线单位按物理 `comm_delay` 入队延后生效。持续计划在每个 tick 开始时仅从剩余未锁定的 `available` 中按需预约当步份额。
2. **P2 环境更新、走廊等比配给与到货入库（每 tick）**：更新天气；走廊超限时按通行权限分档（在途车辆优先于新发车，见 [02 物流](02_economy_logistics_governance.md)）、同档按申请量等比配给（毫单位尾差由独立物流哈希决平）；跨节点 `travel_ticks >= 1`，当步抵达货物并入目的地 `available`，当步即可供 P3 发电与 P6 投料。
3. **P3 电网供需平衡与核冷安全（每 tick）**：电站扣 `1/10` 周期煤/油/氢/核料与冷却水（多电站争同一枢纽燃料/冷却水时按下方“共享池无偏等比分配规则”仲裁）；按连通子图扣除距离线损后分 6 优先级带（`B0–B5`）配电。
4. **P4 统一快照移动、截击与同时射击（每 tick）**：基于 P3 后统一快照推进移动与轨迹相交截击；按03§0关系状态机选择交战双方，同时结算火力、ACTION_LOSS耗材、基建附伤和撤退；封锁快照在下一tick P2/P3生效。**战损跨阶段一致性**：若某设施在 P4 被摧毁或易手，其在 P3 已消耗的燃料与已获配电量属物理已发生事实（不退回燃料，P7 照常结算当步已用电费），但该设施在当步 P6 的生产推进批量强制归零；被毁仓库挂出的未成交 P5 卖单在 P5 前自动撤销，其 `locked_order` 库存与 `available` 库存按相同战损比例损毁，剩余完好部分退回 `available`。
5. **P5 窗口末集合竞价出清（仅 `t % 5 == 4`）**：各 `(枢纽, 货物)` 执行统一出清价双边集合竞价；证券仅在 `t % 10 == 9` 的本阶段出清一次，成交货物从卖方 `locked_order` 原地转入买方 `next_available`（未成交且已到期挂单在 P7 末解锁退回 `available`）。
6. **P6 生产、采掘、科研与施工推进（每 tick 按 `1/10` 周期定额）**：仅从扣除 `locked_subsistence` 后的本地剩余 `available` 中扣减工业与科研投入，产出统一写入 `next_available`（次 tick 可用，杜绝单步全链级联）；每 `200 tick` 结算设施维护。
7. **P7 周期民生财政与缓冲提交（每 tick 末合并缓冲；`t % 10 == 9` 周期结算）**：优先动用 `locked_subsistence`（不足时再动用剩余 `available`）按固定优先级（托管刚兑 → 现役部队口粮 → 水电农基础运行 → 居民民生篮子 → 制造科研）结算消费、发薪征税、合资分红、支持度递推、人口迁移、合同托管与城邦评估；最后执行 `available += next_available; next_available = 0`。
8. **P8 迷雾与权限过滤观测生成（`init` 及 `(t + 1) % 5 == 0`）**：生成带来源、时间戳、置信区间及命令回执的窗口观测。

###### 共享资源池无偏等比分配与两步提交规则（AR-013）

当同一枢纽/分区/矿脉内的多个消费实体 $i \in \{1, \dots, m\}$ 在同一阶段同优先级档位竞争同一有限公共池 $S \ge 0$（包括：同一枢纽 `available[g]` 原料/燃料/水/口粮、同一矿脉剩余可采储量 $R(t)$、同一枢纽剩余可用劳动池 $L_{\text{avail}}$、同一枢纽剩余可用公共仓容 $C_{\text{free}}$）时，严禁按数组遍历顺序先到先得，统一执行**两步无偏等比分配**：

1. **单池等比向下取整与确定性哈希尾差分配**：设各实体经产能、供电与人工上限裁剪后的独立需求为 $d_i > 0$（整数 mU），总需求 $D = \sum_{i=1}^m d_i$。
   - 若 $D \le S$，则每个实体实得 $a_i = d_i$；
   - 若 $D > S$，先计算整数保底份额 $a_i^{(0)} = \lfloor (S \cdot d_i) / D \rfloor$，剩余尾差 $r = S - \sum_{i=1}^m a_i^{(0)} \in [0, m-1]$ 按确定性哈希键 `H(world_seed, "pool_tie", tick, phase_id, pool_id, entity_id)` 升序依次给前 $r$ 个实体各加 `+1 mU`。该分配严格满足 $\sum_{i=1}^m a_i \equiv S$、$0 \le a_i \le d_i$，且将实体列表任意重排后结果逐位相同。
2. **多投入产线与出库仓容的两步提交（r9 制造优先两遍入仓）**：对需要多种投入的产线 $f$，第一步对每种投入 $g$ 及劳动池独立计算其可获配额 $a_{f,g}$ 并求可行批量上界 $\Delta x_f^{(1)} = \min_{g} \lfloor a_{f,g} / a_{r,g} \rfloor$；第二步就剩余公共仓容 $C_{\text{free}}$ 分两遍仲裁（r9，[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)）：第一遍仅由同枢纽**非采掘制造产线**按上述无偏等比规则分配 $C_{\text{free}}$，扣除其实际释放载重后，第二遍再由同枢纽**采掘线（`G1/G2`）**按同一无偏等比规则分配剩余仓容，避免原矿与水挤死民生与制造产出；仅按最终实跑批量 $\Delta x_f$ 扣减各投入与仓容，未用完的预分配额度当场留在 `available` 中。

##### 数值值域、纳单位残差账本与确定性随机流规范（AR-014 / AR-040）

1. **纳单位（`nmU`）预扣投料信用与整机整数释放账本（防拆小批量白嫖投入与防半台整机释放）**：
   - 每条产线 $l$ 维护当前配方的投料信用余额 `line_input_credit[l, g]`（单位：`nmU`，`1 mU = 1,000 nmU`）与产出累加器 `line_output_accum[l, g]`（单位：`nmU`）。
   - 当产线在当步推进批量 $\Delta x \in \mathbb{Z}_{>0}$（单位：`mU` 周期批量，即 $10^{-3}$ 周期）时，对每种配方投入 $g$（单周期定额 $a_{r,g}$），当步精确消耗为 $\text{req}_{\text{nmU}} = \text{round}(a_{r,g} \times 1000) \times \Delta x$（`nmU`）。
   - **双分支精确核减投料信用**：
     - 若 `line_input_credit[l, g] >= req_nmU`：无需从仓库新扣现货（`deduct_mU = 0`），**直接核减线上信用** `line_input_credit[l, g] -= req_nmU`；
     - 若 `line_input_credit[l, g] < req_nmU`：产线必须**先从枢纽 `available[g]` 向上取整预扣整数毫单位**：
       $$\text{deduct}_{\text{mU}} = \left\lceil \frac{\text{req}_{\text{nmU}} - \text{line\_input\_credit}[l, g]}{1000} \right\rceil$$
       若 `available[g] < deduct_mU`，则该批量不可行（按 `available[g]` 反推最大可行 $\Delta x$）；预扣成功后执行 `available[g] -= deduct_mU`、`line_input_credit[l, g] = line_input_credit[l, g] + 1000 * deduct_mU - req_nmU`。
   - **可分货物与不可分整机的分级释放规则（AR-040）**：产出端首先累加 `line_output_accum[l, g] += round(b_{r,g} * 1000) * Δx`（`nmU`）：
     - 对**普通可分库存物品**：当 `line_output_accum[l, g] >= 1,000 nmU`（`1 mU`）时，向 `next_available[g]` 释放整数毫单位 $\text{release}_{\text{mU}} = \lfloor \text{line\_output\_accum}[l, g] / 1000 \rfloor$，并保留余数 `line_output_accum[l, g] %= 1000`；
     - 对 `data/industry.json` 标为 `indivisible=true` 的整机：`whole=acc//1000000; release_mU=whole*1000; acc%=1000000`。例如1250000nmU仅释放1000mU，余250000nmU；不得按不存在的别名判整机。
   - **换线/拆线清零**：产线切换配方或被拆解/摧毁时，该线残留的 `line_input_credit` 与未满释放阈值的 `line_output_accum` 直接报废归零，绝不跨配方挪用。
   - **验证（P076 反例）**：`P076`（`precision_pack = 0.1`）连续推进 10 次 `1 mU`（`0.001` 周期，每次 $\text{req}_{\text{nmU}} = 100\text{ nmU}$）：第 1 次从仓库预扣 $\lceil 100 / 1000 \rceil = \mathbf{1\text{ mU}}$ `precision_pack`，`line_input_credit` 变为 `1000 - 100 = 900 nmU`；第 2..10 次走 `>= req_nmU` 分支依次核减 `100 nmU` 直至 `0 nmU`；第 11 次再次触发预扣 `1 mU`，100% 守恒。
2. **全局除零保护、概率夹取与 `int64` 溢出边界**：
   - **概率统一夹取**：所有随机事件概率（含维护故障率 $\text{clip}(0.08 D_{\text{maint}}, 0, 1)$、机组强迫停运率、网络攻击/反卫星/入轨成功率、AI 失控概率）在抽样前一律执行 $p \leftarrow \text{clip}(p,\, 0.0,\, 1.0)$。
   - **汇率硬值域夹取**：本币兑 RU 汇率硬限制在 $e_p(c) \in [0.05,\, 20.0]$（即 `50 mU .. 20,000 mU`），单步更新后执行 $\ln e_p \leftarrow \text{clip}(\ln e_p,\, \ln 0.05,\, \ln 20.0)$，限制汇率变化范围；不构成其他账户的int64安全证明。
   - **零分母保护默认值**：住房容量 $H_{\text{cap}} = 0$ 时，若 $P > 0$ 则 $H = 0$，若 $P = 0$ 则 $H = 1$；贸易比 $TB_p / \max(\text{GDP}_p, 100\text{ RU})$；全球 GDP 加权均值 ($i_w, \pi_w$) 的各国权重取 $\max(\text{GDP}_p, 100\text{ RU})$；开局或全员未解锁 `F02` 时全球基准利率锚定 $i_w(0) = 5.0\%/\text{年}$；矿脉寿命 $L_k = \text{Reserve}_k / \max(\overline{\text{Extract}}_k^{(20)}, 0.1)$；电网无发电且有负荷时边际电价取切负荷上限 `50.0`，无发电且无负荷时取上一周期均价（初值 `2.0`）。
3. **确定性哈希 PRNG 与超越函数冻结规范**：
   - 任何随机抽样点由唯一元组键 `key = JSON([world_seed,stream_tag,tick,location_id,sub_idx], compact=true)` 经 UTF-8 编码后计算 `SHA-256(key)`，取前 8 字节大端无符号整数 $u_{64} \in [0, 2^{64}-1]$，映射为 IEEE-754 双精度均匀随机数 $u = (u_{64} \gg 11) \times 2^{-53} \in [0, 1)$。
   - 标准正态分布 $\varepsilon \sim N(0, 1)$ 统一由同流 `sub_idx = 0, 1` 生成的 $(u_1, u_2)$ 按确定性 Box-Muller 公式 $\varepsilon = \sqrt{-2\ln(\max(u_1, 2^{-53}))}\cos(2\pi u_2)$ 计算。
   - 算术与超越函数（`exp / log / sqrt / sin / cos / tanh`）在 Python 3.11+（`glibc libm` IEEE-754 binary64 最近偶数舍入）环境下运行，并在每个阶段提交到账本前通过 `int(round(x_mU))` 落地为整数毫单位（数值范围见11），仅保证已冻结运行时指纹内重放；实现验收必须记录解释器、libm、架构和容器镜像摘要，不承诺不同Python3.11+版本逐位相同。

##### 跨阶段提交的补充契约（Round 4）

本章流水线的精确资源锁、金融分账与输入输出精度按 [11 执行契约](11_execution_contract.md) §1执行。P1每tick只预留本tick的1/10需求，P2到货后在P3前补足该tick缺口；P7每tick实际消费并释放未用预留，不把十次预留再作一次周期消费。周期末仅汇总当期十次消费。所有跨区人员/货物均由Shipment承载，P7不瞬移。

### `rift_era/rules/02_economy_logistics_governance.md`

#### 经济、物流、治理与环境

状态：`rift_era_rules_r9`（r6 冻结后按[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订，2026-11-15 用户批准）；跨币清算、股权现金与欠款执行见 [11执行契约](11_execution_contract.md) §2。原型差异亦见该章，不宣称完全一致。

##### 宏观经济闭环与五部门多币种守恒账本（AR-007）

1. **五部门多币种守恒账本（零无源印钞、复式借贷恒等）**：
   - 系统设 `8` 种主权本币（`p = 0..7`）与 `1` 种全球结算单位 **RU**。每种货币 $c \in \{0..7, \text{RU}\}$ 的账户全集由以下五类部门账户构成：
     1. **主权国库与公司专户**：各国国库 `Treasury[p, c]`、国家公司经营现金户 `CorpCash[p, k]`（本币）、增发建设专户 `CapexEscrow[p, k]`（本币，仅进不出国库）、融券保证金锁仓户 `ShortCollateral[p, k]`（本币）及主权外汇储备 `Reserves[p, c]`（RU 及 `F06` 储备外币）；同时对称维护四类显式负债/持仓子账本：融资负债 `MarginDebt[p, k]`（发行国本币）、融券空头股数 `ShortShares[p, k]`（股）、本币做空借款负债 `ShortDebt[p, q]`（借入国q本币，每周期按max(0,i_q+2)/10000计息）与国债持仓面值账本 `BondHoldings[holder, b]`（恒满足 $\sum_{\text{holder}} \text{BondHoldings}[\text{holder}, b] \equiv F_b$）；
     2. **民间居民储蓄池**：各分区/枢纽 `HouseholdPool[r]`（控制国本币）；
     3. **中立城邦金库**：`CityStateCash[m]`（RU）；
     4. **交易与合同托管专户**：`Escrow[id, c]`（挂单锁仓、远期保证金、跨国合同托管）；
     5. **全球清算与 NPC 对手池 `WorldClearPool`**：统一承载世界大宗市场、外汇即期兑换对手盘、融资融券借贷池、NPC 三类证券交易者（基本面 `NPC_Fund`、动量 `NPC_Mom`、噪声 `NPC_Noise`）以及 NPC 全球 AI 推理采购资金。
   - **初始资金禀赋与守恒恒等式（`T = 0`）**：
     - 每个主要国家 $p$：开局 `Treasury[p, p] = 100,000` 本币（`100,000,000 mU`），全国各枢纽 `HouseholdPool` 合计 `50,000` 本币，国内初始余额150,000；含世界池的全球本币总供给 $M_p(0) = 650,000$，央行累计显式发行负债 `CB_Issued[p] = 0`，外储 `Reserves[p, RU] = 0`；
     - 每个中立城邦 $m$：开局 `CityStateCash[m] = 10,000 RU`、城邦居民池 `1,000 RU`；
     - 全球清算池 `WorldClearPool`：开局一次性注入固定本金 **`10,000,000 RU`** 及每种主权本币各 **`500,000` 单位**（其中每国股市首次 IPO 时，从 `WorldClearPool` 一次性划拨该股初始 IPO 参考市值的 `30% / 10% / 5%` 作为 `NPC_Fund / NPC_Mom / NPC_Noise` 的独立初始本金户，**后续交易盈亏严格封闭在各自 NPC 账户内，严禁随市值上涨凭空补钱**）。
     - **有限池**：所有世界池付款受该币余额约束，同批同比缩量。池不得以自己的RU凭空变成本币，也不全额兜底强平；真实外汇两腿、无券回补、未偿坏账见11§2。IPO给NPC分配预算只能从既有池扣，余额不足按比例降低，未使用部分仍是同一池子账户。
     - **守恒定律**：对任一币种 $c$，除掌握 `F02` 的央行执行显式本币发行 $\Delta \text{CB\_Issued}_p(t)$（同时等额增加 `Treasury[p, p]` 与央行发行负债 `CB_Issued[p]`）外，任何交易、发薪、消费、征税、换汇、融资、分红、补贴与违约均严格为上述五部门账户之间的**等额借贷划转**，全系统各币种净存量恒满足：
       $$\sum_{\text{五部门账户 } A} \text{Balance}[A, p] - \text{CB\_Issued}[p] \equiv \text{Const}_p(0), \qquad \sum_{\text{五部门账户 } A} \text{Balance}[A, \text{RU}] \equiv \text{Const}_{\text{RU}}(0)$$
   - **每类交易的复式借贷分录与现金不足规则**：
     - **外汇兑换 / 进出口结汇**：国家 $p$ 用本币买 RU（或进口付汇）$\rightarrow$ 借记 `Treasury[p, p]`（含 `0.2%` 手续费），贷记 `WorldClearPool[p]`；同时按当期 $e_p$ 借记 `WorldClearPool[RU]`，贷记 `Reserves[p, RU]`（或出口方账户）。跨币种永不直接相加或凭空生灭。
     - **工资—消费—税收—利润闭环（每周期 `P7`）**：
       - **发薪**：经营方从 `CorpCash[p, k]` / `Treasury[p, p]` 按技能档位工资（正式空间规范：普工 `10`、技工 `18`、工程师/科研 `32`、军人 `15` 本币/劳动单位；战略原型简化为统一基准工资 `5` 本币/劳动单位）向所在地 `HouseholdPool[r]` 实付工资 $W_k^{\text{paid}}$；
       - **消费**：`HouseholdPool[r]` 在可用余额内按本地枢纽参考价采购民生篮子物资，货款实付入对应供货方 `CorpCash` / `Treasury`（居民池现金不足时按可用现金等比缩减购买量，不透支）；
       - **可分配现金利润 $\Pi_k^{\text{cash}}$ vs 估值参考盈余 $\Pi_k^{\text{val}}$（AR-007 核心闭环）**：
         - **真实现金利润**：$\Pi_k^{\text{cash}}(c) = \text{Rev}_k^{\text{realized}}(c) - \text{InputCost}_k^{\text{paid}}(c) - \text{ElecCost}_k^{\text{paid}}(c) - W_k^{\text{paid}}(c) - \text{MaintCost}_k^{\text{paid}}(c)$（未售出累库产品不产生现金收入；负利润不再次扣款：已经支付的费用不重复补贴；未来现金不足时按11申请股东实缴，欠薪记应付款）。
         - **公司所得税（C20）与分红（`d_k`）仅以正现金利润 $\max(0, \Pi_k^{\text{cash}})$ 为基数**：公司税 $T_{\text{corp}, k} = \tau_{\text{effective}} \cdot \max(0, \Pi_k^{\text{cash}})$ 从 `CorpCash` 划入 `Treasury`；税后可分配现金利润 $\Pi_k^{\text{dist}} = (1 - \tau_{\text{effective}})\max(0, \Pi_k^{\text{cash}})$ 中，外部股东分红 $d_k \cdot s_{\text{ext}, k} \cdot \Pi_k^{\text{dist}}$ 实付划入外部股东账户，政府只收其持股对应股利；其余 `(1-d_k)*Pi_dist` 留 `CorpCash`。当 $\Pi_k^{\text{cash}} \le 0$ 时，公司税与分红恒为 **`0`**！
         - **NPC 估值参考盈余（C17）**：$\Pi_k^{\text{val}}(c) = \max(0.15\,VA_k(c),\, VA_k(c) - W_k(c)) - \text{MaintCost}_k(c)$ **仅作为只读指标用于计算 NPC 基本面公允价 $V_k$**，绝不进入任何现金账户、税基或分红派发（例如实收收入100、实付工资120、其他成本0时，现金利润-20；其中已付120不能再付一次20。估值VA=100时Pi_val=15仍只作报价）。
2. **标准民生消费篮子（每 `20.0` 平民人口单位 / 周期）**：
   - **生存底线**：`food × 1.2` + `water × 0.8`（缺 `food` 时可按 `1.35×` 自动动用本地 `grain` 应急，满足度封顶 `0.75`）。综合口粮满足率 $s_{\text{food}} < 0.80$ 时，人口自然出生率归零、饥荒死亡率上升、当地劳动效率降至 $0.4 + 0.75\,s_{\text{food}}$，且计分项 $Q_{\text{life}}$ 二次方骤降。
   - **生活与医疗**：`consumer_goods × 0.6` + 市政供电 `electricity × 0.4` + 基础 `medicine × 0.20`；全部平民进阶篮子另需 `medical_supplies × 0.05`；解锁 `A11 再生医学` 后可配给 `gene_therapy × 0.02` / `20.0` 人口（见下节 AR-018）。
3. **每窗口双边集合竞价与关税**：
   - 每个贸易枢纽每窗口末（`t % 5 == 4` 的 `P5`）按商品独立匹配买单 $(q_b, p_b^{\max})$ 与卖单 $(q_s, p_s^{\min})$，以全部有效限价及上次价为候选价格，依次取最大成交量 $Q^*$、最小失衡、最近上次价、较低价，得统一出清价 $P^*$（与证券相同的四级规则，见下文“NPC市场与参考价”；控制国可征收枢纽关税 $\tau_{\text{tariff}} \in [0, 0.30]$）。成交仅在交货枢纽原地转入买方 `next_available`，跨城调拨须另占物理运力。
4. **欠薪停工与主权破产重整（AR-011）**：
   - 周期支付硬优先级：**① 托管到期债务与国债本息 → ② 现役军队口粮津贴 → ③ 水电农基础发薪与电价上限补贴 → ④ 制造业与科研发薪**。当期欠薪比例 $\delta_{\text{unpaid}} \in [0, 1]$ 直接导致次周期工人按 $0.85\,\delta_{\text{unpaid}}$ 比例旷工降产（严禁破产国家白嫖免费劳动力）。
   - **破产重整触发条件（防留小额零头规避）**：若连续 `3` 周期国家可用流动资金 $\text{Treasury}_p + R_p / e_p < 0.01 \cdot \max(\overline{\text{Tax}}_p^{(20)}, 25)$（即低于近 20 周期均税的 `1%`，留 `0.001` 现金无法规避），且近 `10` 周期累计未偿欠薪额与违约展期本金之和超过近 `10` 周期财政总收入的 `20%`，自动触发**主权破产重整**：托管抵押资产按合同优先过户给对应抵押债权国；若无先前国债违约扣分则国际信用扣 `-0.25`（若已因同批国债违约扣过 `-0.30` 则不重复扣减）；非口粮/非锁仓国储每周期按参考价折价 `20%` 向 `WorldClearPool` 强制拍卖偿还欠薪与逾期债务。

##### 人口动态与分区/全国双层口径（v1.3，无承载上限，AR-018）

来源：[0012](decisions/0012_v13_population_finance_forex_ai.md) 第 1 条。

1. **分区级结算（正式空间规范）与全国级聚合（战略原型近似）**：
   - **正式空间引擎**：每工业周期在 `P7` 对每个有人口定居的分区/枢纽 $r$ **独立结算**出生与死亡（人口以整数 mU 记账，向零截断），严禁被围困断粮或住宅被毁的孤立城市跨断路免费共享他城空房与余粮：
     $$\Delta \text{Pop}_r = \text{Pop}_r \cdot (b_r - d_r), \qquad b_r = 0.30\% \cdot F_r \cdot H_r \cdot (1 - 0.6\,D_p) \cdot f_{\pi, p} \cdot f_{\text{unrest}, r}, \qquad d_r = 0.10\% \cdot (1 - 0.5\,M_{\text{eff}, r})\cdot m_{A11, r}\cdot(1 + 0.5\,\text{Pollute}_r) + d_{\text{famine}, r}$$
   - **非空间战略原型（`prototype/sim.py`）**：因无空间分区，按全国单一聚合池 $(P_p, H_{\text{cap}, p}, F_p)$ 计算，显式标注为单区近似。
2. **各分项精确定义与边界保护（AR-014 / AR-018）**：
   - **口粮系数 $F_r$ 与合成蛋白营养上限（`P090`）**：
     - $s_{\text{food}, r}$ 为本区当期实际入户食品满足率。$s_{\text{food}, r} \ge 1$ 时 $F_r = 1$；$0.8 \le s_{\text{food}, r} < 1$ 时 $F_r = (s_{\text{food}, r} - 0.8)/0.2$；$s_{\text{food}, r} < 0.8$ 时 $F_r = 0$，且饥荒死亡项 $d_{\text{famine}, r} = 0.3\% \times (0.8 - s_{\text{food}, r})/0.8$（否则 `0`）。
     - **合成蛋白份额追踪（`P090` vs `P031`）**：每个库存池对 `food` 维护标量属性 `synthetic_food_share` $\theta_{\text{syn}} \in [0, 1]$（`P031` 入库按 `0.0` 加权混合，`P090` 入库按 `1.0` 加权混合，跨城运输与进出口随货批加权传递）。当居民消费 `food` 的 $\theta_{\text{syn}} > 0.30$ 时，不影响生存饥荒线 $F_r$，但计入 $Q_{\text{life}}$ 的有效食品多样性满足度封顶为 $s_{\text{food}}^{\text{qual}} = \min\big(s_{\text{food}, r},\; 1.0 - 0.30\cdot\frac{\theta_{\text{syn}} - 0.30}{0.70}\big)$（全合成蛋白饮食 $\theta_{\text{syn}} = 1.0$ 时上限恰为 `0.70`）。
   - **住房系数 $H_r$（含零分母保护）**：本区住房容量 $H_{\text{cap}, r} = 100 \times \sum_{f \in \text{P110}_r} \alpha_{\text{avail}}(f)$（`P110` 装机 `cement 20 + steel 5` + C09 资金成本，常驻维护工 `0.5`，每 20 周期维护 `cement 0.2`）。
     - 若 $\text{Pop}_r == 0$，定义 $H_r = 1.0$；
     - 若 $\text{Pop}_r > 0$ 且 $H_{\text{cap}, r} == 0$，定义 $H_r = 0.0$（严禁除零）；
     - 若 $0 < \text{Pop}_r \le H_{\text{cap}, r}$，$H_r = 1.0$；若 $\text{Pop}_r > H_{\text{cap}, r} > 0$，$H_r = \max\big(0,\ 1 - 4\,(\text{Pop}_r - H_{\text{cap}, r})/H_{\text{cap}, r}\big)$。
   - **发展指数 $D_p \in [0, 1]$**：$D_p = 0.5 \cdot \min(1,\dfrac{|\text{已知}_p \cap (A \cup F)|}{20}) + 0.5 \cdot \min\!\left(1,\ \dfrac{\text{人均实际入户民用品}}{0.03}\right)$。
   - **医疗系数 $M_{\text{eff}, r} \in [0, 1]$**：$M_r = \dfrac{|\text{已知}_p \cap \{A04, A08, A11\}|}{3} \times s_{\text{med}, r}$，$M_{\text{eff}, r} = \min(1,M_r) \cdot (1 - 0.5\,\bar{\delta}_{B1, r})$（C05）。
   - **再生医学配给量与劳动参与率（`A11` 定量闭环）**：
     - 解锁 `A11` 后，本区 `gene_therapy` 标准需求为每周期 `0.02` 单位 / `20.0` 人口（即 `0.001 × Pop_r`）。设实际入户配给满足率为 $s_{\text{gene}, r} = \min\big(1.0,\; \text{ConsumedGeneTherapy}_r / \max(10^{-6}, 0.001\,\text{Pop}_r)\big) \in [0, 1]$；
     - 自然死亡率乘子为 $m_{A11, r} = 1.0 - 0.30\,s_{\text{gene}, r} \in [0.70, 1.00]$；
     - 本区平民劳动参与率为 $\ell_{\text{part}}(r, c) = 0.65 + 0.05\,s_{\text{gene}, r} + 0.13\,I_{\text{mob}}(p, c) \in [0.65, 0.83]$（未配给 `A11` 且未动员时恒为 `0.65`）。
   - **出生/死亡技能归属、占领人口归属与军职守恒**：
     - **技能归属**：自然新生人口 `100%` 进入本区普通劳工（`general_worker`）池；自然与饥荒减员按本区三档平民技能（普工/技工/工程师）当前人数比例等比扣减。
     - **占领归属**：分区 $r$ 的常住平民人口随该区留在原地，由当前实际控制国 `controller(r)` 组织生产、发薪、征税并计入 `controller(r)` 的 $U^{\text{pop}}$（受占领区合法性系数 $\psi_{\text{legit}} \in [0.15, 0.50]$ 折减）。
     - **军职人员守恒与战损减员**：部署作战单元时，所需军职人力 $\text{Crew}_u$ 从枢纽人口池转入编队在役账本 `Formation.crew_mU`；在役期间其口粮由编队随队补给承担（不重复计入枢纽平民消费篮子，也不参与枢纽平民出生/自然减员）；在 `P4` 交战或轰炸中，若单元损失生命值 $\Delta H_u > 0$，以P4期初H_old为分母，损伤先裁min(H_old,damage)，同步按比例核销crew（见03）（阵亡人员永久核销，绝不回到平民池）；编队在友方枢纽解散时，仅幸存剩余 `crew_mU` 退回该枢纽人口池。
   - **建成区与城市建设槽位**：每座在运住宅区使所在枢纽的城市制造业槽位上限 `+10%`（战略原型按全国合计 `140 + 20 × 住宅区`）。

##### 货币、外汇与央行（v1.3，AR-001 / AR-011）

1. **独立货币与 RU**：每个主要国家有本币；中立城邦与世界清算池以 **RU** 标价。汇率 $e_p(c) \in [0.05, 20.0]$ 表示 `1` 单位本币 = $e_p$ RU，开局 `1.0`。
2. **时间与利率单位统一口径（AR-011）**：`1 年 = 100 工业周期`。年化基准利率 $i_p$、信用利差 $s_p$、年化通胀率 $\pi_{\text{ann}, p} = 100 \times 100\,\pi_p$ 均以**年化百分数（%/年）**表示；换算为单周期小数利率时必须除以 `100 × 100 = 10,000`（即 1 个百分点/年 = 每周期 $10^{-4}$）。
3. **汇率更新方程（每周期 `P7`，正式规范，AR-001）**：
   $$\Delta \ln e_p(c) = \text{clip}\!\left(-0.08\,\frac{\text{Imp}_p^{\text{RU}} - \text{Exp}_p^{\text{RU}}}{\max(\text{GDP}_p^{\text{RU}},\, 100)} - 0.15\,\text{clip}\!\left(\ln\frac{e_p(c-1)\,\text{CPI}_p(c-1)}{\text{CPI}_w(c-1)},\, -0.20,\, 0.20\right) + 0.5\,\kappa_{\text{cap}}\,\text{Credit}_p\,\frac{(i_p - \pi_{\text{ann}, p}) - (i_w - \pi_{\text{ann}, w})}{10{,}000} + I_p + \Delta_{\text{capflow}, p} + \Delta_{\text{crisis}, p} + \Delta_{\text{def}, p} + \sigma\,\varepsilon_p,\; -0.05,\; +0.05\right)$$
   更新后执行硬值域夹取：$e_p(c) = \text{clip}\big(e_p(c-1)\cdot \exp(\Delta \ln e_p(c)),\; 0.05,\; 20.0\big)$。
   - **贸易收支项**：$\text{Exp}_p^{\text{RU}} - \text{Imp}_p^{\text{RU}}$ 为本周期商品、AI 推理服务与跨境电力的净出口（RU）；分母 $\max(\text{GDP}_p^{\text{RU}}, 100)$ 防止零分母。
   - **购买力平价（PPP）回归锚**：$-0.15\,\text{clip}(\ln(e_p\,\text{CPI}_p / \text{CPI}_w), -0.20, 0.20)$，抑制无锚随机游走。
   - **实际利差套息项（含 C29 信用调节）**：年化实际利差除以 `10,000` 折算为单周期率（例如 `5pp` 利差在 $\kappa_{\text{cap}}=1, \text{Credit}_p=1$ 时直接贡献 $0.5 \times 5 / 10000 = +0.025\%/\text{周期}$，此为正式规范单位，原型仅作近似）。
   - **全球加权基准 $i_w, \pi_w, \text{CPI}_w$**：8 国按 $\max(\text{GDP}_p^{\text{RU}}, 100)$ 加权平均；若 `T=0` 或全员未掌握 `F02`，锚定 $i_w = 5.0\%/\text{年}$。
   - **央行干预项**：$I_p = \text{clip}\big(R_p^{\text{sell}} / \max(M_p\,e_p, 100),\, -0.03,\, 0.03\big)$。
   - **资本账户项（C31）**：$\Delta_{\text{capflow}, p} = \kappa_{\text{cap}}\,\text{clip}\big(0.01\,\text{NetPortfolioInflow}_p^{\text{RU}} / \max(\text{GDP}_p^{\text{RU}}, 100),\, -0.01,\, 0.01\big)$。
   - **危机与违约冲击项**：危机期 $\Delta_{\text{crisis}, p} = -0.01$；当周期发生国债违约时 $\Delta_{\text{def}, p} = -0.05$（**在 `clip(..., -0.05, +0.05)` 内部一同裁剪**，绝不突破单周期 `±0.05` 限幅；仅在钉住破裂后的下一周期放宽总限幅至 `±0.15` 一次）。
4. **央行政策（需 `F02`；未掌握时 $i_p = i_w$，不能发行、干预或钉住）**：
   - 基准利率 $i_p \in [0, 20]$（%/年；`F06` 储备货币国下限 `−1`）。
   - **显式货币发行**：每周期发行额 $\Delta M_p^{\text{issue}} \le 2\% \times M_p$，同时借记央行发行负债 `CB_Issued[p] += ΔM`、贷记国库 `Treasury[p, p] += ΔM`（并计入 NFA 负债项，见 [07 评分](07_scoring_and_resources.md)，按07记录同额历史RU现金book与发行负债book，不以实时汇率重估；真实交易风险另测）。
   - **钉住**：按本章末尾“参数和费用边界”的先算候选、真实FX干预、后判破裂规则；失败不回溯改汇率，下期放宽限幅一次，20周期禁重设。
5. **通胀（C02 + C10）**：
   $$\pi_p(c) = 0.90\,\pi_p(c-1) + 0.10\,\Big(0.5\,\text{clip}(g_{M,p} - g_{Y,p},\, -0.02,\, 0.02) + 0.5\,\text{clip}(\Delta \ln \text{CPI}_p,\, -0.02,\, 0.02) - \text{clip}\big(2\times 10^{-5}(i_p - 10^4\pi_p(c-1) - 2),\, -2\times 10^{-4},\, 2\times 10^{-4}\big)\Big)$$
   年化通胀 $\pi_{\text{ann}, p} = 10^4 \pi_p$ 超过 `5%` 时，每超 1 个百分点全国支持度每周期 `−4 mU`；工资按 20 周期滞后指数化。
6. **进出口与国家间撮合**：进口以本币按 $e_p$ 与 `WorldClearPool` 换汇支付 RU（手续费 `0.2%`）；出口卖单将货物锁入 `locked_order`，成交后买方付 RU、卖方收 RU 并结汇入本币或留存外储 $R_p$。

##### 证券市场、穿透产权与保证金状态机（v1.3，AR-009 / AR-010 / AR-039）

1. **六家国家公司与设施—公司两级穿透产权（AR-010 / AR-039 严格归一守恒）**：
   - 每国固定设立 `6` 家国家公司：采掘（`mining`）、材料（`materials`）、制造（`manufacturing`）、能源（`energy`）、物流（`logistics`）、科技（`tech`），每家**固定总股本恒为 `1,000,000` 股**（开局 `100%` 即 `1,000,000` 股由本国政府持有）。
   - **设施级直接股权（`F04`）与国家公司注入份额（`F01`）的正交分解（AR-039）**：
     - 对东道国 $A$ 境内属于行业 $k$ 的任一设施 $f$，其 `1.000`（`1,000 mU`）总产权严格正交分解为**未证券化的直接专项股权** $\text{direct\_share}_f[p] \ge 0$（如外资 $B \ne A$ 通过 `F04` 持有的合资/独资直接份额，或特定未注入公司的双边托管份额）与**已注入 $A$ 国国家公司 $k$ 的公司化份额** $\text{corp\_share}_f \in [0, 1]$：
       $$\text{corp\_share}_f = 1.000 - \sum_{p \in \{0..7\}} \text{direct\_share}_f[p]$$
       （对标准本国国有设施，无外资直接合资时 $\text{direct\_share}_f[\cdot] \equiv 0$、$\text{corp\_share}_f = 1.000$；若外资 $B$ 通过 `F04` 持有 `40%` 合资股权且其余 `60%` 归属 $A$ 国国家公司 $k$，则 $\text{direct\_share}_f[B] = 0.400, \text{direct\_share}_f[A] = 0, \text{corp\_share}_f = 0.600$；外资独资厂 $\text{direct\_share}_f[B] = 1.000, \text{corp\_share}_f = 0$）。
     - **直接份额在设施层直通分账，公司化份额在国家公司 $k$ 合并核算**：
       $$VA_k = \sum_{f \in \text{Sector}(A, k)} \text{corp\_share}_f \cdot VA_f, \qquad W_k = \sum_{f \in \text{Sector}(A, k)} \text{corp\_share}_f \cdot W_f, \qquad \text{Maint}_k = \sum_{f \in \text{Sector}(A, k)} \text{corp\_share}_f \cdot \text{Maint}_f$$
     - **最终穿透权益恒等式（AR-039 严格和为 1）**：任一主体 $p \in \{0..7, \text{NPC}\}$ 对设施 $f$ 的穿透权益份额定义为：
       $$\text{eff\_share}_p(f) = \text{direct\_share}_f[p] + \text{corp\_share}_f \cdot \frac{n_{p, k}}{10^6}$$
       由于 $\sum_{p \in \{0..7, \text{NPC}\}} (n_{p, k} / 10^6) \equiv 1$，对任意股权结构恒有：
       $$\sum_{p \in \{0..7, \text{NPC}\}} \text{eff\_share}_p(f) = \sum_{p} \text{direct\_share}_f[p] + \text{corp\_share}_f \cdot 1 \equiv 1.000$$
       （**反例验算**：当本国设施无外资合资 $\text{direct\_share}_f[\cdot]=0, \text{corp\_share}_f=1.0$ 且未上市 $n_{A,k}=10^6$ 时，$\text{eff\_share}_A(f) = 0 + 1.0 \times 1 = \mathbf{1.000}$，绝不等于 `2.0`；上市出售 `49%` 股份后 $\text{eff\_share}_A(f) = 0.510, \text{eff\_share}_{\text{ext}}(f) = 0.490$，总和恒为 `1.000`）。
2. **首次公开发行（`F01` IPO）与二级发售专户（`C30`）账本（AR-010）**：
   - **固定总股本下的国有存量股转让**：无论执行 IPO（`F01`）还是二级发售（`C30` `secondary_offering`），公司总股本始终保持 `1,000,000` 股不变，出售的均为政府持有的国有股，且**全部非本国政府股东（含外国政府与三类 NPC 交易池）的累计持股总数硬上限为 `490,000` 股（`49%`）**，本国政府持股恒 $\ge 510,000$ 股（`51%`）。
   - **IPO（`F01`）**：未上市公司首次挂牌出售国有股（上限 `490,000` 股，若预留 `C30` 空间可首发如 `300,000` 股），募资款直接入 `Treasury[p, p]`。
   - **二级发售专款（`C30`）**：已上市公司每 `100` 周期至多追加出售 **`100,000` 股（即固定总股本的 `10%`）**，且受外部总持股 $\le 490,000$ 股约束。成交募资款直接锁入该行业建设专户 **`CapexEscrow[p, k]`**：
     - 建造本行业新设施时优先从 `CapexEscrow[p, k]` 扣减资金；
     - **防撤单套现**：用 `CapexEscrow[p, k]` 启动的建设项目若被取消、拆解或出售，退回的资金与残值**原路退回 `CapexEscrow[p, k]`**，永远不得转入自由 `Treasury[p, p]`。
3. **证券交易与债券状态机**：详见11§2，普通买单100%预锁、融资50%现金加真实借款、空头冻结卖款+50%保证金；整股、IPO/增发外售≤49%、同价比例配给。每周期末一次证券集合竞价：候选价格取全部有效限价及前收盘价，先最大成交量、再最小失衡、再最近前价、再较低价；无成交沿用前价（IPO初值按max(.1,中性公允价)），不能取不在可成交区间内的任意中点。价格范围常规[.8,1.2]前价，IPO[.1,2*参考价]。股票费用名义金额.2%，实付世界池。

##### 债券与信用

债限=max(1000,2*近20周期税收合计)，不足20期补0，等价40*max(mean20,25)。**不能把max移入求和**。发行期限20/50/100周期，票息年化max(0,i+s)，每周期票息=面值*票息/10000。所有券利息先付、到期本金后付，比例清偿、欠息资本化、现金/外储先支付后判违约，详见11§2。债券市场报价是每1单位面值的价，holder_face本身已是面值，不再乘券总Face。

年化税基=100*max(mean20Tax,25)，利差s=1+4*债务/年化税基+10*(1-Credit)+5*近100期发生违约周期数+战争利差。s>30时停止新发债；被动超债限不删债。违约每国每周期一次：Credit-.30（最低.10），危机10周期，支持度-100mU，FX附加-.05并受总变动夹取；永久计终局违约项。

###### NPC市场与参考价（有限预算）

商品枢纽无成交时沿用上次价，初值10*w_cat本币；商品集合竞价采用与证券相同四级规则并扣真实税费。世界池每国每周期每种库存货采购/出售上限40单位，中点参考锚10*w_cat RU，r9 起实行双向点差（买价 `11.5*w_cat` RU、卖价 `8.5*w_cat` RU）；出售只能用其真实库存（开局每种库存货10000单位，作为显式世界初始物资禀赋记入清单，非每期再生），买入受余额限额。出口禁运不能从同池免费洗去原产标签。

**世界池实装口径（r7 [决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)，r9 双向点差 [决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)，参数见 runtime_rules.world_pool）**：命令 `trade/pool_buy`、`trade/pool_sell`（`hub_id`、`good`、`qty_mU`）为立即成交否则撤销的请求；单位买价 `buy_price_ru_mU = ceil(11.5 * w_cat * 1000)`、单位卖价 `sell_price_ru_mU = floor(8.5 * w_cat * 1000)`（中点参考 `price_ru_mU = round(10 * w_cat * 1000)`）。P1 受理时即锁定（买方锁本国 RU `reserves` 中 `ceil(qty_mU * buy_price_ru_mU / 1000)`，须先经有限池真实换汇；卖方锁 `hub_id` 处的真实可用库存），同 tick 的 P5 一次出清，未成交部分原路退回。40 单位上限按每国、每种库存货、每个方向（买/卖）分别计，P1 按已受理请求预占，未成交部分释放。卖给世界池：全部国家全部货物的付款请求按世界池 RU 当时余额同比缩量（比例向下取整+哈希尾数），按成交量付 `floor(qty_mU * sell_price_ru_mU / 1000)`，收款按批次经济产权分账（政府批次入 `reserves`）。从世界池买：只对该货 P5 开始时的真实世界库存成交，同一 P5 卖入的库存下一 tick 起才可买；超额同比缩量；付 `ceil(qty_mU * buy_price_ru_mU / 1000)`。交收只在本国主权 Hub；世界池↔Hub 计为一段不计过境的非合格运输腿，原产国与路径保留，开局世界库存原产为 `world`（出口信用 0）；买方只能抽取出口管制/禁运允许其接收的原产批次，不能借池洗标。世界池库存不计入任何国家的 eta、仓容或 NFA。

每公司NPC三账户报价：Fund在P<.95*fair挂买(.05*可用现金/P上限1000股)，P>1.05*fair挂卖(.05*库存上限1000股)；Mom按前两收盘差符号同方向交易上限500股、用现金/库存5%；Noise用独立H流均匀三选买/卖/不动，上限100股、现金/库存1%。报价中心分别fair、前价*(1+clip(上期收益,-.05,.05))、前价*(.98+.04*u)，先裁涨跌停再整数化。AI金融只能看到对这些冻结订单的带噪估计，不能读未来选手订单。市场无买方则不成交，不能按公允价凭空融资。

##### 金融危机传导（v1.3）

- **触发**：本国与至少一个势力的03§0 relation=WAR；关键进口被封锁（口粮、燃料任一满足率 < 0.8）；国债违约；外汇储备 < 近 20 周期月均进口额的 10%（钉住国）；（0013 C03）某电网黑网 tick ≥ 30% 且覆盖 ≥ 30% 人口。触发后 10 周期内任何原因只刷新剩余期限至 `10` 周期、不叠加当期强度（0013 S4；持续触发可刷新期限，但单周期危机汇率项恒为 `−0.01`）。
- **效果**（处于危机期的每个周期）：NPC 基本面公允价 ×0.8；噪声交易者挂单中心下移 2%；汇率方程加入 $\Delta_{\text{crisis}, p} = -0.01$。
- **连锁强平**：每次竞价后重算保证金；跌破维持线者进入下次竞价同一强平优先档，同档按可成交股数/现金比例配给，余股哈希决平，不按账户ID先到先得（11§2）。
- **做空本币**：债务记ShortDebt[p,q]（借款人p、币种发行国q），年利率max(0,i_q+2)%，真实q币借贷/抵押/FX受池约束。钉住是本章末尾有界自动干预计划，不是央行无限承接义务；池或外储不足即缩量并按规则判破裂。

##### 电力市场与跨境电力

物理分配与现金采用 [05](05_industry_system.md) 的逐路径成交报价结算：买方实际账单≤其保留买价；国库限价补贴须P1真实预留。发电及线路所得都来自这一笔已预留受端付款，不生成节点价格差补贴。不得继续使用Round3的有损潮流DAG价格递推。跨币结算必须通过有限池真实换汇，缺币缩量，电量不赊账；统计CPI的电价为本期实际负荷加权成交价，无供电沿用前价并另记欠供。

##### 多模态物流网络、输水渠与在途状态机（AR-029）

七类物理走廊边（公路、铁路、河运、海运、空运、高压电网、输水渠）在 L2 网络中完全物理隔离（水、电与普通货物绝不混用线路），造价与能耗按连接两枢纽的 L1 路径格数 $D$ 结算：

| 走廊/模态 | 前置 | 每 `10` 格造价与工期（港口/机场按座计） | 周期容量上限 | 运载工具绑定、速度与能耗 |
|---|---|---|---|---|
| **1. 公路网（G1 / G2）** | `BASE` / `L01+L02` | `G1`：`stone×4, cement×2`（`4` 周期）；`G2`：`steel×3, cement×6, stone×4`（`8` 周期） | `G1`：`30`（含无车人力基荷 `8`/周期，耗普工 `1.0`、速 `4` 格/tick）；`G2`：`100`/周期 | `vehicle`：`G1` 载 `15`/趟、`8` 格/tick、耗 `fuel×0.06`；`G2` 载 `18`/趟、`14` 格/tick、耗 `fuel×0.04`（兼容 `ground_drone`） |
| **2. 干线铁路** | `L03` | `steel×8, cement×6, basic_parts×2`；`12` 周期 | `320` / 周期 | `locomotive` 载 `80`/趟，`20` 格/tick，每 `10` 格耗 `fuel×0.05` 或电 `0.8`（`L09` 重载翻倍至 `640`，`L11` 磁浮速度 `36` 格/tick） |
| **3. 内河航道** | `BASE` / `L04` | 天然河道免费（人力驳运基荷 `12`/周期，耗普工 `1.0`、速 `6` 格/tick）；`L04` 渠化 `cement×6, steel×3`（`8` 周期） | 天然 `40` / 渠化 `180` | 渠化后通行 `freighter`：内河载 `120`/趟，速度 **`12` 格/tick**，每 `10` 格耗 `fuel×0.03` |
| **4. 远洋海运** | `L04+N04` | 两端建临水港口（`steel×20, cement×24, basic_parts×8`，`20` 周期） | 港口装卸 `240`/周期（`L10` 扩至 `600`） | `freighter` 载 `200`/趟，`10` 格/tick，每 `20` 格耗 `fuel×0.14` |
| **5. 航空走廊** | `L05` | 两端建机场（`steel×16, cement×28, electronic_parts×6`，`18` 周期） | 机场起降 `60`/周期 | `transport_aircraft` 载 `20`/趟，`45` 格/tick，每 `20` 格耗 `fuel×0.35`；`air_drone` 载 `4`、`36` 格/tick |
| **6. 高压电网** | `E02` | `copper×6, steel×4, cement×2`；`8` 周期 | 单回 `60` / 双回 `120`（`E09` 超导 `240`）电/周期 | 线损 `1.5% / 10 格`（`E07` 降至 `0.9%`，`E09` 超导 `0.2%`，封顶 `35%`） |
| **7. 输水渠（引水干渠）** | `A01` / `L06` | `A01` 支渠：`cement×3, stone×4`（`4` 周期）；`L06` 跨流域干渠：`cement×12, steel×6, basic_parts×2`（`12` 周期） | `A01`：`40 water`/周期；`L06`：`160 water`/周期 | 仅输送 `water`；蒸发渗漏损耗 `A01` `2% / 10 格`、`L06` `1% / 10 格`；逆高差泵送耗电 `0.5 / 1.2` 电/10 格 |

货物普通单位载重1；vehicle5、ground_drone4、air_drone2、armored_unit15、artillery_unit12、locomotive25，其他整机按其制造投入总载重（至少1）；迁移人口载重1。按整数车调度、全程燃油与返程、WAIT_UNLOAD/STRANDED状态、第三方保护和到货溢出，统一见11§3。不得卸货后瞬移车辆。

##### 国内治理、支持度恢复与迁移守恒（AR-019）

1. **技能人口培训（`R02`）**：默认在岗学徒制需 `20` 周期缓慢转化；建设技术学院（`R02`）后，普工→技工需 `6` 周期（耗 `lab_supplies×0.2`），技工→工程师/科研人员需 `12` 周期（耗 `lab_supplies×0.5`）。
2. **全透明地方支持度递推方程（`local_support` $\in [0, 1000]$ mU，AR-019 恢复斜率对齐）**：
   每个分区 $r$ 对当前控制国 $p = \text{controller}(r)$ 维护标量 `Support_p(r, c)`（本土初始 `720 mU`；新占领非主权区初始 `280 mU`、收复主权区初始 `550 mU`），每周期 `P7` 按下式确定性更新：
   $$\Delta \text{Support}_p(r, c) = \text{clip}\!\Big( 20(s_{\text{food}} - 0.85) + 12(s_{\text{cg}} - 0.65) + 8(s_{\text{med}} - 0.50) + 8(e_{\text{emp}} - 0.75) - 30(\tau_{\text{tax}} - 0.20) - 16\,\text{Fatigue}_p - 10\,\text{Pollute}_r + 12\,\text{Autonomy}_r + \mathbb{I}[F05 \in \text{Known}_p]\cdot\big(4\,s_{\text{soc}, p} - 8(1 - s_{\text{soc}, p})\big) - 12\,\mathbb{I}[\text{sovereign}(r) \neq p] + \Delta_{\text{event}}(r, c), -45, +25\Big)$$
   其中 $s_{\text{soc}, p} = \text{SocPaid}_p / \text{SocNeed}_p \in [0, 1]$ 为 `F05` 社保实付率（足额发放得 `+4 mU/周期`，欠付按缺口扣至 `-8 mU/周期`）。
   - **恢复斜率验算（对齐 `+18..+25 mU/周期` 承诺）**：当本土分区保障 `100%` 口粮、民用品、医疗与就业（$s_{\text{food}}=s_{\text{cg}}=s_{\text{med}}=e_{\text{emp}}=1.0$）、停征重税（$\tau_{\text{tax}}=0.05$）、解除动员与零污染（$\text{Fatigue}_p=\text{Pollute}_r=0$）、下放自治留成（$\text{Autonomy}_r=0.50$）时：
     $$\Delta \text{Support} = 20(0.15) + 12(0.35) + 8(0.50) + 8(0.25) - 30(-0.15) + 12(0.50) = 3.0 + 4.2 + 4.0 + 2.0 + 4.5 + 6.0 = \mathbf{+23.7\text{ mU/周期}} \in [18, 25]$$
     （即便在 $\tau_{\text{tax}}=0.10, \text{Autonomy}_r=0.30$ 下仍达 **`+19.8 mU/周期`**，与文案承诺完全一致！其中 $s_{\text{food}}, s_{\text{cg}}, s_{\text{med}}$ 在方程中夹取于 $[0, 1.20]$）。
   - **可见性一致性（消除 V01 反推矛盾）**：控制国对本国受控分区 $r$ 的全部支持度与人口方程输入（含本区 `Pollute_r`）享有 **100% 精确观测**；`V01 环境监测网络` 的作用是解锁**外国未控分区精确污染、跨国污染溯源及全球累积排放 $E_{\text{glob}}$ 距临界点精确余量**（未解锁 `V01` 时对外域与全球排放仅见 `±40%` 区间）。
   - **四档确定性治理状态机（消除 `< 150` 未满 6 周期的状态空白）**：
     - **正常稳定（`GOV_STABLE`）**：`Support >= 450`，`red_streak = 0`；
     - **一级黄警（`GOV_WARN_DISCONTENT`）**：`300 <= Support < 450`，`red_streak = 0`，劳动效率 `-10%`，每周期 `0.3%` 普工/技工向国内高福祉枢纽迁移；
     - **二级橙警（`GOV_ALERT_STRIKE`）**：`150 <= Support < 300`，**或 `Support < 150` 但连续周期数 `1 <= red_streak < 6`**！在此状态下可用劳动 `-35%`、实收税款 `-50%`、技工/工程师外流 `0.8%/周期`；每周期若 `Support < 150` 则 `red_streak += 1`，一旦 `Support >= 150` 则 `red_streak` 立即清零；
     - **三级红警（`GOV_CRISIS_PARALYSIS`）**：`Support < 150` 且 `red_streak >= 6`，设施可用劳动 `-75%`、非军用过境吞吐 `-60%`；当 `Support` 回升至 `>= 150` 时立即退出红警回到二级橙警（`red_streak = 0`）。
   - **迁移**：只按11§3的原技能比例、住房并发预约和Passenger Shipment执行；P7发起而非立即转入目的地。
3. **紧急动员政令（带 2 周期爬坡与 4 周期锁定期）**：
   - 开启紧急动员后，劳动参与率在 `2` 周期内按 `+0.065/周期` 线性升至 `0.78`（配给 `A11` 时最高 `0.83`），军工排产上限 `+15%`，同时每周期累加 `Fatigue_p = min(1.0, Fatigue_p + 0.035)`；开启后至少持续 `4` 周期方可下达解除指令。
   - 解除动员后，劳动参与率在 `2` 周期内按 `-0.065/周期` 回落至基准，疲劳度按 `Fatigue_p = max(0.0, Fatigue_p - 0.025)` 线性消退（下限 `0.0`）。

##### 资源采掘与环境守恒

12源的G1产量/电/人力来自 [runtime_rules.json](data/runtime_rules.json):extraction；G2产量×2、电×1.6、人力×1.25，需L01+I01，建设steel12+cement12+basic_parts4、工期12；G1建设steel4+cement4+basic_parts1、工期4。维护每20周期basic_parts .1/.2。有限矿实采=min(期初余量,额定*品位*可用率*供电*劳动*尾矿因子)，尾矿因子rho≥.3为1，否则.25+.75*rho/.3；Reserve=0严格零，不能靠.25底数产矿。

水系是DAG。每周期上游至下游：自然本地产流N≥0与上游实际出流相加为In；生态预留=.2*In，余量才能被采水/跨流域调水（调水总量≤.4*In）。生态水不入玩家仓，沿下游流出；多分叉按地图固定非负权重和1分水。不得用max(.2*W0,...)凭空保底。各取水口同级比例分配，未取水往下游一次，不向每个下游复制。

A01水库每座容量200、初始0。gamma=min(.7,.35*Nres)，目标出流=(1-gamma)*In+gamma*基准流；若In较高，将多余水存至容量上限，剩余下泄；若In较低，仅补min(目标-In,现存水)；全程In+旧蓄水=新蓄水+实际出流+实际取水。水电Q=实际可用出流/基准流夹[0,1.2]，干涸可0；同流域额定总量超过潜力时同比摊薄。水电经过的水仍向下游出流，不重复消耗。

biomass存量按.08*B*(1-B/Bmax)再生，B<.4Bmax时率.04且soil=.85；恢复≥.5Bmax连续10周期soil=1。采出不超过存量。

污染数值仅取runtime_rules.environment：Pol_new=max(0,(.98-.02*s_rem)*Pol_old+sum(e_recipe*实际批次*(1-.8*CCS)))，s_rem=min(1,实投remediation_agent)，须V02；没有P093“治理配方”（P093是电子战）。Pollute=Pol/(Pol+100)。全部10个排放源可装P107 carbon_capture_unit1，火电净电-15%，其他额外1.5电/周期，未供足附加电则本拍CCS=0。V02实投率同时使安全污染惩罚乘(1-.5*s_rem)，不是只Known就免费减半。（r8，[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)：P001/P002/P005/P007 的e_recipe各×0.55，为0.275/0.165/0.22/0.165；P070为0.2见决策0014。）

全球E_new=.99*E_old+sum(本期实际排放)，非负；局地清理不重复扣全球排放历史。天气扰动标准差×(1+.5*min(1,E_old/50000))；V08每次60周期、冷却120，实付修复剂2+10电/周期，当期不足即不生效、不补时；目标+/-15%及下风向3区反向变化，多国叠加clip[-.25,.25]。未获同意波及第三国，首次生效扣Credit .10。

##### 多元战略路线的结构支撑

- **贸易港航中心**：控制海峡运河（`L04/L06`）与远洋船队，赚取单向净过境收益与城邦依托分，须防范海空破交封锁。
- **规模自动化制造中心**：依托成熟芯片与自动化/柔性线（`C03 + I05/I07`）进口原矿出口高附加值整机，须保障海铁原料生命线。
- **能源与资源强国**：早期凭富集能源或 `E03/E05/E06` 跨境电力与氢能出口获利，须在矿脉步入 `< 30%` 尾矿期前完成产业转型。
- **高科与许可核心**：深耕 `R02/R06/R07/C04`，通过标准化技术许可向盟友输出工程包并共享全球落地规模计分。
- **城邦联盟组织者**：以稳定民生工业品、共同防御与高国际信用凝聚 `36..48` 个城邦特许经营权。
- **军事安全强国**：以精确侦察制导力量夺取关键咽喉与护航霸权，同时受后勤承载上限、治理合法性折价与动员疲劳硬约束。

##### 周期顺序与原型边界

P7顺序只在 [10第5节](10_system_coupling.md) 定义：付款预留来自P1，P7不能先分红花掉已经预留的债务资金；本期FX更新只影响下一周期交易，逆序输入读c-1。金融纯现金经营利润与估值盈余严格分离。原型差异清单见11§5，本章不宣称模拟器已经实现多币闭合账本。

##### Round 4 参数和费用边界

- GDP_RU用于汇率分母，取本期市场参考价计的实际产出减实耗中间品及电费，合计夹到≥100；gY为上述非负实际产量指数的log增速（基准价格固定开局价，前期分母≥100），gM为全球本币存量log增速。CPI=.40*(food价/初价)+.30*(cg价/初价)+.15*(实付电价/初价)+.15*(medicine价/初价)，各价格无成交沿用前值；CPI下限.01。sigma_FX=.002，使用01独立正态流。
- capital_control_bp为0时kappa_cap=1，否则.3，控制费按bp/10000从外流方现金划入本国国库；不凭空缩掉本金。I=实际央行出售RU/max(M*e,100)，夹±.03；买RU为负。钉住仅是一项自动干预计划：先按无干预方程算候选log变动，再取使log(e/e_target)回至±.01所需的I（夹±.03），按M*e*abs(I)申请真实FX；池不足/储备不足即缩量。不能宣称所有情况下都能维持钉住；若实际结果偏离目标>.01，记破裂、20周期禁止重设，下期允许±.15一次。绝不为了达到目标创建货币或倒改已成交汇率。
- 名义税率tau_tax∈[0.05,0.50]，周期初冻结F01资格与税率；有效税率tau_effective=min(0.55,tau_tax*(1.1 if F01 else 1.0))。每次工资扣实际付款方，工资税按实际工资*tau_effective扣居民入国库；消费税对实际已交付的居民采购按同率附加、预锁现金包含税。公司税用同税率对正现金利润，避免对未实现产出征税。自治留成从本区应收税划入本区居民公共池，余入国库；不把税款复制成两份。欠薪以应付-实付记账，工人收到多少现金才可消费多少。
- 金融m_p=clip(1/(i/100+.05),5,15)，公司fair=max(.1,m_p*100*mean20(Pi_val)/1000000)，再乘C03停电和危机因子；中性fair固定m=10。证券VWAP20无成交沿用最近成交价，无历史则首发价；未上市不参与交易估值。
- 每种民生品每周期采购上限：food/water/electricity1.2倍标准，cg与两类药2倍标准；先食水、再医疗、市政、日用品，现金不足同档同比缩量。供给明确归实际物权者并实付，国有仓卖给居民也须划转；无需成交价的免费配给须有国库补贴，不能同时再收居民钱。
- 人口f_pi=max(.7,1-.02*max(0,pi_ann-5))；f_unrest为Support<300时.8否则1；s_soc需求0时取1，delta_event为本期已归因战争/违约/黑网等明确事件的合计，不接受任意奖励。出生按前期平民人口，死亡不超过本区人数。
- 城市生产/公共槽基数20，住宅带来的槽位=floor(20*(1+.1*在运住宅数))；住宅本身不占生产槽。容量下降不强拆现有设施，只拒绝新增。同国设施/矿/编队等实体上限见runtime_rules。仓库模块工期4周期，P110工期8周期，资金成本按C09；建造付款给所在地居民建设服务池，不凭空删除现金。升级收目标外壳与现有健康结构的建材差额（各物品max(0,diff)），工期目标档-原档至少2周期；旧残值不自动退款。


- 融资年利率=max(0,i_issuer+2)%，借券费2%/年，单周期除10000；融资本金≤自由流通市值25%、全球借券≤实际可出借库存与流通股25%之较小者。超额申请同比裁剪，未付费用资本化为明确债权，不免息也不发现金。外币做空借款只能从世界池真实q币库存借入，须50%RU抵押、限额为该池期初q币余额25%，年利率max(0,i_q+2)；以实际FX两腿交易，平仓须归还q币本金利息，不能只注销负债。
- 世界池债券承销使用真实本币，每国每周期最多承销其期初该币余额10%，按价格优先/同价比例。债券单位面值参考价为未来每期票息及到期本金以当前max(0,i+s)/10000逐期折现之和；剩余0期的本金价1。投资者下限价单，世界池不买高于此价债券；同币现金不足缩量。二级市场与股票同集合竞价规则，按面值mU配给。
- 居民池内部保持币种维度；占领改变工资/税币，不把原余额直接改名为控制国币，消费换汇仍走真实对手（r9 明确：当枢纽控制国本币居民户余额不足以支付当拍民生采购且该枢纽存有其他主权币种居民储蓄时，仅就差额经 `WorldClearPool` 按 `原币 → RU → 控制国本币` 两腿即期换汇补足）。设施所属国家公司issuer在建成时固定，军事控制变化不自动换ticker或改公司化权益；征用通过实际股份/产权转移并记外交后果。


##### Round 6 采购与世界池观察项

居民每tick对同一种物品在同一Hub多个合资格供应者间，先按前窗已冻结的含税/手续费到户价从低到高分档；同价档按各供应者真实可售available量比例采购，mU尾差按01哈希，余额不足先缩居民总需求再分供应量。国有/私有/外国供货一视同仁，只买本地已到货物权，不读未来报价；实际款逐笔付真实供货人。军需/敌对动作不混入居民篮子。

世界池每货每国40单位/周期限额暂保留（OR-016为平衡观察，不把未跑引擎说成已解决）。同一P5阶段须把**所有国家与所有物品**的世界池买入付款请求一起按RU可用余额同比缩量后成交，禁止先按商品ID/国家排队耗尽。世界池库存买入不是末端消费，不能生成eta分母或出口/运输回执；只有后续真实合资格消费才确认。历史RU现金/NFA可因真实出售变化，属于实体交易收益而非销毁军需领奖。Round6场景文件包含高价值货抢购资金池压力用例；正式64seed须报告资金耗尽周期、出口品类集中度及路线得分，不未经测试声称无抽干竞赛。

所有战争/敌方判断引用03§0，封锁率引用03§7；军事行动耗材与资本化修理分别按07分类，不再视为一般消纳。

### `rift_era/rules/03_warfare_diplomacy_intelligence.md`

#### 军事、外交与情报

状态：`rift_era_rules_r9`（r6 冻结后按[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订，2026-11-15 用户批准）。机器表为 [military.json](data/military.json)，物品/配方沿用 [industry.json](data/industry.json) 稳定ID。观测与末端回执见 [11执行契约](11_execution_contract.md)。不宣称军事引擎已实现。

##### 0. 双边关系与战争状态机（OR-003）

每一无序势力对{a,b}（8大国及每个独立城邦）维护唯一relation∈{PEACE,WAR,TRUCE}，开局PEACE；防务同盟、通行和情报共享是独立合同标志，不是自动参战状态。`at_war(a,b)`当且仅当relation=WAR。本文及01/02/05/06/10的“敌方/交战/战争”全部引用该谓词；第三国与a交战不等于与a的盟友交战。

P1收齐本tick合法命令后先应用双边已接受的停战/和平条款，再同时处理宣战集合，最后统一校验军事目标；所有席位用同一结果，不按座位先后判敌。宣战需要target（大国或独立城邦），不得自宣、不得对已吞并失效势力宣战。WAR中重复宣战拒绝、不刷事件；PEACE/TRUCE的declare_war即时变WAR，开启一个war_id，记录本tick宣战者集合为aggressors，未宣战方为defenders；同tick双方都宣战则均为侵略方。仅执行一次行动损耗；有未到期停战时另记毁约-.35（同事件不叠普通宣战信用罚）。战争身份在该war_id内不随胜负更换。

| 关系 | 自动交火 | 主动动能攻击/封锁/截击 | 普通移动/贸易 | 进入/退出 |
|---|---|---|---|---|
| PEACE | 禁止，包括同区第三方 | 拒绝ERR_NOT_AT_WAR；可先在P1宣战，再依全批关系执行 | 依ACL/合同，无强占 | 单方declare_war→WAR |
| WAR | 只对该双边敌人，需合法观测/射程 | 允许，实际动作照付07自身损耗 | C26禁运；交战不自动转产权 | 双方接受type6立即停火→TRUCE或PEACE |
| TRUCE | 禁止 | 拒绝；须先毁约宣战→WAR | 恢复非禁运交易，遵守DMZ | 期限到→PEACE，绝不自动重新开战 |

延迟到达或既有持续任务在实际P4执行前再次检查当前关系；停战即停止旧attack任务开火。不宣而动能攻击不允许；目标只是与盟友交战也不能射击。S03/S06/C12/S08等隐蔽/非动能敌对行动可在PEACE实施，记录行动损耗并按归因信用规则处理，不暗中改变公开战争状态。公开禁运/收紧外国ACL/征用也属于敌对政策行为，损耗见07，但不自动开启WAR。盟约触发后盟友必须自行宣战或实质援助履约；中立第三方在战区不自动成为目标，误射/附伤不得默认破坏其产权（附伤只作用WAR对象控制且非第三方独有的设施/边）。

type6 `truce_dmz`新增`mode=armistice|peace|cession`（默认armistice）：双方接受的P1立即停止相互交火；armistice在[t_accept,t_accept+10*duration_cycles)为TRUCE，达到expiry_tick的P1转PEACE；peace立即PEACE；cession同时按双方签署的region_ids转让**出让方拥有主权的**分区，第三方物权不变。占领不因停火自动获得主权或没收设备。撤军期限t_accept+10*withdraw_cycles之前旧占领军只能向合法退出方向移动，逾期DMZ违约记-.35并使该对变WAR，违约方为aggressor（双方逾期则双方）。战争利差C27对每国取活跃war_id角色加点最大值（非求和），全部战争结束后20周期线性退出；金融危机以存在任一WAR为战争触发条件。

城邦也是双边主体，可被宣战，任何国家不能因“中立”而免费射击它。其守军若存在按同一规则自卫，不主动宣战。城邦对type6只在全部初始主权区已返还、提案国部队已撤出时自动接受armistice/peace；不自动同意cession。占领其全部原主权区连续240周期且各区Support≥650时，P7发生一次annex事件，改主权、关闭其自治经济与对外条约、结束其全部WAR；剩余城邦现金/物资按真实转移交接，不复制，第三方产权保留。AnnexCount只数近200周期唯一annex事件，不数占领次数或分区数量。仅签保护条约不吞并。

##### 1. 编队与实物部署

每编队1–12个同域单元（Air最多8）；四域Land/Air/Sea-Surface/Sea-Sub，水面与潜艇不能混编。部署整台扣库存，并按固定crew从所在地平民技能池转为军职（先普工、再技工、再工程师）；不足整条拒绝。新部署HP满、士气.85、疲劳0；继承资产原产/成本标签，拆编不刷新HP或寿命。和平每人每周期food .06、water .04，工资15本币。移交军籍不产生人口或默认训练科技。

火力列顺序：对地/防空/对海/反潜；消耗列：弹药/燃油/电池，每交战tick（燃油亦用于移动tick，移动与交战同拍只扣一次）。无目标且不移动不耗油弹；弹药不装仓外凭空供应。

| unit_id | 域 | 配方 | 装机 | crew | HP | 火力 | 护甲 | 跳/周期 | 射程/跳 | 消耗/战斗tick |
|---|---|---|---|---:|---:|---|---:|---:|---:|---|
| infantry | Land | BASE直接编成 | ammunition×2 | 1 | 100 | 18/6/2/0 | 10 | 1 | 0 | 0.5/0/0 |
| motorized | Land | P036 | vehicle×1 | 2 | 120 | 26/10/4/0 | 22 | 3 | 0 | 0.8/0.6/0 |
| armored | Land | P054 | armored_unit×1 | 2 | 180 | 48/8/8/0 | 55 | 2 | 0 | 1.2/1.2/0 |
| artillery | Land | P055 | artillery_unit×1 | 2 | 90 | 56/22/28/0 | 12 | 1 | 1 | 2/0.6/0 |
| ground_drone | Land | P059 | ground_drone×1 | 0.2 | 85 | 32/12/4/0 | 20 | 2 | 0 | 0.8/0/0.5 |
| escort | Sea-Surface | P056 | escort_vessel×1 | 3 | 240 | 24/36/52/40 | 48 | 3 | 1 | 1.5/1.5/0 |
| submarine | Sea-Sub | P057 | submarine×1 | 2 | 160 | 18/0/68/45 | 30 | 2 | 1 | 1.5/1/0 |
| aircraft | Air | P058 | aerial_unit×1 | 1 | 110 | 46/54/48/28 | 18 | 5 | 2 | 1.5/1.8/0 |
| air_drone | Air | P060 | air_drone×1 | 0.1 | 75 | 34/28/30/18 | 12 | 4 | 2 | 1/0/0.8 |
| swarm | Air | P094 | swarm_unit×1 | 0.2 | 80 | 42/38/35/20 | 15 | 4 | 1 | 1/0/1 |
| energy_weapon | Land | P095 | energy_weapon×1 | 0.5 | 150 | 30/85/40/0 | 45 | 1 | 1 | 0/0.4/0 |

步兵是编制ID，不是库存good；其他装备必须实际制造/进口。普通弹药P044，精确弹药P046；运输机P053不直接变作战飞机。G10须消耗P094成品，不能以未加工零件绕过制造。能量武器常规火力需.5电/tick本地B0，射击火力乘实得电比例，额外拦截见§3。

##### 2. 移动、补给与同时交战

移动沿L2合法域路径，Land陆路/桥隧，Sea沿水面，Air沿空域并在友好机场补给；每条边长度换算`1000 progress_mU`，每tick前进`speed*1000/10/terrain_cost`，进度残差保留，跨边有余量可继续但总进度不增加。陆地成本：平原/港湾1，丘陵/荒漠1.5，山地2.5，林沼2；海空1。燃油不足按已预留油比例缩速；机械化零油停，步兵/炮兵徒步可.35速。敌对双向过同一边的轨迹相交时在相交点停并按边两端地形中对进攻较不利者交战。多方同点同快照，最后统一推进。

补给半径BASE2跳，G02装vehicle×2的野战站5跳。半径仅允许创建补给运输单，不瞬移物资；须实际走Shipment并入Formation随队仓（每单元20载重）。无补给的远军可用既有随队库存，不能远程扣首都物资。

每tick P4冻结H_old、crew_old、位置、弹药和合法追踪。对目标域使用military.json的domain_channel。选择满足at_war、射程内且当前q≥.2的敌单元；未发现单元不参加自动射击，主动bombard分区只能打可见设施/产生统一区域附伤，不能偷读隐藏敌军ID。陆地近战仅距离0；射程外无15%免费伤害。

攻击者每单元一个射击预算。若存在n个可攻击域，各域基础火力除以n（不是每域同时全额）；同域按敌方期初HP比例分摊。供给倍率为弹药/电池/需要时电力的最小满足率，零需求项取1；具备melee的单位在同区对Land可用`.15+.85*r`，其他通道一律r，无弹不能防空或隔海格斗。消耗按分配到该单元的实际可用量，不重复扣同一编队库存。

有效火力=基础火力×HP比例×地形攻击×供给×制导×(.5+.5*Morale)×(1-.4*Fatigue)×姿态×科技。G10蜂群士气因子恒1。地形陆攻：平原1、丘陵.9、山.7、林沼.8、荒漠1.05、港湾.85；空对地：1.1/.95/.8/.75/1.15/.9；其他1。Land目标护甲地形加成0/12/30/20/-5/25，其他域0。承伤乘`100/(100+armor+terrain_armor)`。

**同步核销**：`damage=min(H_old,sum(raw_damage)); H_new=H_old-damage; dead_crew=floor(crew_old*damage/H_old)`；只对H_old>0的单元计算，damage=H_old时全部crew阵亡。对同一人不同时再算自然减员；军人死亡不返回人口。HP100、damage75只损失75%兵员，damage100无除0。修理HP不复活兵员，战力另乘`min(1,crew/current_required_crew)`；补员从枢纽实际征入。

Morale每tick减`.5*damage/H_old+.02*I[food_or_water_short]`，满补且无战+.01，夹[0,1]；Fatigue战斗/强行军+.025、驻停满补-.05，夹[0,1]。撤退阈值按本次任务开始HP基准的累计损失比例或Morale<.2；向最近合法补给点退，平距H决平。退路全断时投降，幸存crew成为被俘非劳动人口，战争结束按原国送返；完好装备40%耐久作为战利品，余损毁，一次记账。

姿态preserve/assault/bombard的火力.85/1/1.15，附伤率基数.005/.025/.060、周期上限.08/.25/.65。各tick实际附伤=`min(本周期余上限,base/10*sum(ground_FP)/1000*(1-Rcollat))`，同区设施/边按剩余耐久同比；只在有实际射击时计。bombard每周期至少发生一次则**实际被轰击目标区对其当前controller的Support**-300mU、攻击者Credit-.05，不能每tick重复扣。

##### 3. 改装、高阶军事和轨道

友好枢纽停驻2周期改装，A/B各一个：电台communication_equipment×1（P018，需G01，撤退遗弃20%降8%）；sensor×2（P017，q+.2上限.95，反潜×1.25）；radar_module×1（P047，需G05）；ew_module×1（P093，需G09，敌q×.6、精确伤害×.65、蜂群火力×.4）。B可选precision_ammunition（P046，每次用与普通弹药同量）、composite×2（P010，需I04，护甲+8、速×1.15油×.85）、medical_supplies×1+basic_parts×1（卫勤）。重复同类效果不叠。

精确倍率q<.35取1，.35–.6取`1+3*(q-.35)`，≥.6取1.75；附伤减少`clip(2.4*(q-.35),0,.6)`。非精确装药倍率1/附伤减少0。驻友好枢纽每周期每单位最多恢复25%HP，每恢复1.0最大HP消耗basic_parts1+medical_supplies.2（复合甲另composite.2）；野战卫勤最多5%HP，按相同比例扣材料。G02提高野战上限到10%，不改变单点修理成本。

- G07：联网、配电台与sensor、同区至少两种unit_id，火力×1.2，共享q=.92*本区友军最高q（取与自身q较高者）。G12在前述条件外再×1.1，指挥枢纽毁坏/失联冻结联合条令10tick，旧本地任务继续。
- G11：P095 energy_weapon；每套每周期最多1次拦截，P1预约5电额外B0并从当周期常规射击预算扣除对应时段火力，P3足额才判.6概率拦截一枚来袭precision_ammunition/hypersonic_missile或Air单元射击包。部分电按比例降低概率，耗实际电；不回溯P3追加负荷。同拍多个目标按H排序，未选的正常承伤。常规.5电/tick与拦截5电是两个明确预算。
- N09：P096 reusable_launcher，需地面S5制造（grade4），S3/S5发射场可用，寿命20次发射，翻修superalloy .5；普通发射整备2周期，satellite P061+fuel8+pure_chemicals2，可复用燃料×.3。每站每次1载荷；发射场为S3/S5公共槽，另装communication_equipment1+computing_equipment1。
- N10：P098 hypersonic_missile，射程8跳，target须当前q≥.5；消耗1整弹，经至少1tick抵达，未拦截使目标S1–S3一条存活产线损毁（多线按H），较高外壳或走廊损失25%最大耐久（健康/修复见05），不跳过军品制造链。
- N11：P099 orbital_platform，地面S5制造，发射占1轨道位，在轨360周期；每平台1线只产P081/P087且产量×1.5。原料真实上行、成品真实下行：每周期每个平台最多20载重，需地面可复用运载器1次往返（计1次寿命、fuel2+superalloy.5），货物到达次周期才可用，断运无原料停产。
- 基础轨道固定3层×8槽×1位=24；首个完成N12的国家使公共容量扩为3×8×2=48，已有星不迁移。新增位仅N12国家可申用；同拍申请按H(seed,tick,slot,cmd)决平，失配申请不扣载荷、等下一拍。卫星寿命180，N12本国新发270；平台360不受此延寿。N08至少3星+C08提供通信及洋面监测；N12至少8星提供陆海q.9，不穿透潜航隐蔽。
- N12 asat：q≥.5可见目标，消耗hypersonic_missile1+guidance_module1，1tick后.8命中；同层剩余寿命×.7，20周期内新星寿命×.85。同期多发命中只对每次实际被毁目标产生一次碎片事件，已毁目标无第二次奖励/损害。非交战信用-.15。
- L12：≤8格桥隧消耗structure_module40+steel80+cement120+metamaterial4，120周期，容量800标准载重/周期，兼容陆铁并另设同容量高压线；人工岛structure_module80+steel160+cement300+metamaterial8，240周期，新增一近海Hub。所有建材在施工所在地预锁，不远程扣首都。

##### 4. 情报与网络指令

S01装crypto_module1；S02监听S1公共槽+communication_equipment2，6跳通信q.55。S03消耗cyber_suite1+10当周期有效cyber算力（需AI09才有该算力增益；无AI09可用计算设备1运行10电B4替代基础行动），冷却10周期/发起国/目标Hub；成功率`clip(.6+.08*(Latt-Ldef)-.4*I[S04],.05,.9)`，L=已知S线最高tier+有效AI网络强度。归因率.25，有S04 .65；成功回退C06/C10/E07/L07/L11持续ceil(5*p)窗口，或暂停F03/F06一次竞价；相同目标效应只刷新、不叠加。金融目标40周期冷却。

S03 steal_tech成功给予一个被合法看见的在研tech理论成本-20%（不重复），classified免疫普通窃密。steal_model按同一成功率、成本与冷却，从当前已观测的目标DC取最高可见模型副本gamma .7。C12每次耗quantum_module服务所在枢纽2电/周期、延迟2窗口观察未S05升级研究所的classified ID/草案，发现率.15（S04时.55）；只观察不直接解锁。S05每枢纽chip2升级crypto_module后免疫C12。

S06每窗口最多4假目标，每个cyber_suite .1，持续10窗口，仅向与投放区有观测覆盖者生成轨迹。S04识别规则见11。S07仅为防御韧性，持续时长按`max(1,ceil(original_windows*.25))`窗口，没有零日攻击/破译功能。S08耗cyber_suite2+ew_module1+20有效cyber算力（或计算设备2+20电B4），每40周期一次，冻结目标条件计划5tick，必归因Credit-.1，Coercion事件+.15持续20周期。

##### 5. 九类合同与城邦

合同均需双边签署，条款固定，不接受代码。触发谓词仅`always`、`at_war(a,b)`、`controls(p,region)`、`cycle_ge(c)`，只读上一周期快照；最多8谓词AND，不可引用其他合同履约。合同通用字段为双方、开始/结束周期、币种、可选质押资产及份额；必须结束>开始且长度10..720。签约同时预锁首期义务；共享资产份额已质押不得二押。结算同到期同优先级同比，非按合同ID抢钱。

| type | params必填字段 | 结算与结束 |
|---|---|---|
| 1 periodic_swap | hub_a,hub_b,good_a,qty_a_mU,good_b,qty_b_mU,period_cycles（1..100）；可用currency/amount代一侧 | DVP两侧实际交付；跨境电力子项用corridor_id,qty_mU,price_cap_ru_mU，按实际潮流，周期末退超限价差额先扣卖方`corp:energy` RU、不足再用卖方`reserves` RU补足后判违约 |
| 2 sovereign_loan | currency,principal_mU,annual_rate_bp（0..5000）,due_cycle,collateral[] | 贷方真实付本金，票息/10000，欠付同02债务逻辑；抵押按不超过未偿债的评估残值过户，多余份额返还 |
| 3 transit_right | corridor_ids[],max_flow_mU,toll_cap_ru_mU | 授权不超过合同流量；同边多权合并取最优许可且不叠加容量，战争不取消中立第三方已在途物权 |
| 4 joint_venture | hub_id,profile_id,recipe_id,shares_mU[2],inputs[2],mode（industry或research）,tech_id可选 | shares和1000；实缴锁仓后施工。research须R10、双方前置满足，按04共享理论，各自验证 |
| 5 tech_license | tech_id,fee_ru_mU | 已Verified卖方可许可，买方前置仍检查，同tech理论减免只一次；许可生产落地信用按实际卖方分摊总量不超过买方规模50% |
| 6 truce_dmz | mode:armistice/peace/cession（默认armistice）, region_ids[],withdraw_cycles（1..5） | 接受时立即按§0停火；期满PEACE不复战；cession转出让方主权并将未质押国有设施/线/矿/仓产权与底层经营归属同步过户接收国，不改第三方产权；逾期DMZ按§0处理 |
| 7 defense_pact | response_cycles=2,min_aid_ru_mU=50 | 被宣战方受攻后盟友须2周期内宣战或实缴≥50RU的有效军需援助（目录值且受方实际消耗）；空禁运不算履约 |
| 8 intel_sharing | region_ids[],min_quality_mU（0..1000） | 每周期仅转发本国合法视野快照，原observed_tick不刷新，不能递归提高q |
| 9 joint_embargo | target_nation,good_ids[] | 拒绝新成交/新合同；旧合同不能自动免责，按履约或自致违约处理 |

第三国阻断且已锁足货物可不可抗力退预付款；主动宣战方不可免未履约净义务，信用-.25。拒防务-.25、毁停战-.35、普通断供-.15，信用夹[.1,1]，同一事件不重复扣不同标签。中立国制裁救济权持续40周期、仅针对归因对象与受损价值以内财产，不是永久没收许可。信用修复仅对使用回执≥100RU目录值的真实对外履约，每事件+.004、每周期最多+.008；同一凭证不能通过改合同复用。

城邦经济采用runtime_rules表：初始人口由seed确定10..20，金库10000RU、民间池1000RU（该新增禀赋计入RU初始总量），一个主Hub、住宅容量100、基础水源16、2座矿（类型按当地矿种、BASE定额），无现金即降开工。矿工工资每工5RU实付民间池；居民每周期food .06P、cg .03P、medicine .01P、water .04P，限现金且按此序采购，缺物保留钱；矿产超过20周期自用储备后按10*w_cat RU挂卖，每周期最多G1产量，双边同价比例。每周期政府向民间池移转不超过50RU的余额补助，无钱不付。共同资金守恒，不能随市值/人口自动补金库。电力需求.02P，只有实际电网/发电设施供应，不从商品仓取electricity。

效用EMA初值trade/vital/coercion=0、security=.5，每周期alpha=2/21更新，4周期选伙伴。trade=min(1,近20期末端使用回执目录值/20/500)，vital=近20期由p供应且实用的刚需目录值/同期需求目录值（0需求取0）。ProtectFP为城邦本区及1跳内p非敌驻军实际ground+sea火力，ThreatFP为同范围与p/城邦交战的敌军火力，HostileBorderFP为同范围与城邦交战的p火力；AnnexCount为p近200周期吞并城邦数。security=clip(.5+.5*(Protect-Threat)/(Protect+Threat+100)-.4*AnnexCount,0,1)，coercion=clip(Hostile/500+.5*embargo+S08event,0,1)。J=.30trade+.25vital+.20security+.25Credit-.35coercion。

最低J .35（港务.50、保护.65），有合格提案才选。现任J≥阈值时新者须>现任+.03，否则保留；并列H(seed,cycle,city,nation)最小。固定合同40周期，不因4周期排名易位提前转产权；到期重选，旧投资direct_share保留，不强压至20%。resource_jv固定投资方20%权益，需实缴G1建设材料20%与200RU经营资金；port_lease只授40周期通行，费率.1RU/载重；protectorate只建立防务约束，无主权转移。aid款不购买额外评分，城邦不接受任意无限期限/免费资产条款。

##### 6. 研发保密与系统耦合

open速度1.1、standard1、classified .9且现金运行费+20%；只C12在目标无S05时可见classified ID。R06许可减理论50%，验证不减。战争C25机组停运×(1+2*(1-Qsec))；C26禁运归责按§5；C27主动/被动利差+2/+1pp，停战20周期线性退出；C28跨国输电容量×min(1,min(CreditA,CreditB)/.6)。AI情报C18/无人C19读上一周期有效部署，不读同拍未来供电。


本章每一次射击、军事移动、有效封锁/截击及敌对行动的耗材用途标为ACTION_LOSS，由P7按07结算；Credit已在.1或MilCap已封顶均不豁免损耗。双方射击各自付损耗，不能仅以侵略方标志决定是否扣分。


##### 7. 封锁、港口拒入与破交（OR-004）

每条走廊分别维护物理健康h与按目标国q的阻断率B[edge,q,t]。封锁不能被用来免费摧毁中立物权。

1. **控制边**：有经营控制权者用corridor_policy关闭某国ACL时，该国新入边容量为0；已在途按11掉头/滞留，不瞬移或自动销毁。对本国无约定许可可保持关闭；对外国实际收紧许可后每个持续限制生效tick生成07敌对政策损耗事件，已有合同违约另按03§5处理。玩家施加的持续限制即使当tick没有发货也记损耗，避免靠阻吓使对方不发车后免费维持伤害；初始无任何外国通行安排的自然不可达边不算玩家行动。
2. **海上/港口/陆路封锁**：`military/blockade`指定编队、edge_id、target_nations。陆军须在陆路端点，Sea-Surface/Sea-Sub须在海边/港口相邻水域，Air只可作护航/截击不占领港口；每国最多指定该编队一条边。目标必须是WAR对象，友方/中立目标拒绝。编队本tick实际取得所需弹药/燃料/电池且对指定边的地理观测q_edge≥.2方有效，不可在本tick另完整射击/移动（共享一份行动预算）。
3. 从P4期初快照计算针对q的A=全部有效封锁编队相应域火力，D=q及与封锁者WAR的有效护航火力（仅在该边实际escort任务的编队）；A=0时b=0，A≥2D+50时b=1，否则b=A/(A+D+50)。同阵营多队先合火力再算一次，不能叠b。每目标一条边的最终B=max(该目标ACL拒入标志,b)。P4结果在下一tick P2/P3生效；已失效/离开编队下一拍b=0。输电/输水只有边控制拒入或物理战损可断，舰队封锁港口不无条件切地下电缆。
4. 新入边可用载重=`floor(base_capacity_per_tick*h*(1-B))`，所有同档申请按01比例仲裁，没通过的留起点。现存Shipment不再重复占入边额度。有效海上封锁并不按每批重复扣同一编队耗材；每编队每tick只记一次实际ACTION_LOSS。
5. **在途截击**：`military/interdict`只能通过本国可见在途接触别名（`military.shipment_contacts` 中的 `contact_id`，绝不暴露外国内部序号）选当前q≥.2、处于编队有效射程跳数内且运输者、货物所有者均为WAR对象的Shipment；中立承运人或中立货物不允许直接射击，存在敌方搭载不取消第三方保护。双方如有交战编队先按普通同时射击，截击只能使用剩余射击预算，火力通道按承运工具物理域取用（`freighter`用`sea`，`transport_aircraft/air_drone`用`air`，其余陆运用`ground`）。命中份额d=min(.25,有效攻击火力/(100+有效护航火力))。可分货损floor(q_mU*d)，不可分货保持整台而HP按d下降，HP归0才销毁；运具每次HP减d，<=0毁，货物余部在当前边端点生成原物权残骸仓（受仓/运力约束），不直接给攻击者库存。战损记受害者book损失，攻击者只付自身损耗、不按杀伤领奖。无HP历史的旧Shipment运具初始HP=1，不与车队库存重复建实体。
6. `Blockade_r`用于受害国p的Qsec：按本区入边**完好额定周期容量**K加权，`sum(K*B[edge,p])/sum(K)`，无入边取0；物理毁坏只进健康/供给缺口，不再重复算敌方B。CargoFlow/Phi只算真实通过并最终合资格使用的回执，不为“宣布封锁”增加流量。封锁者可能损失咽喉分，这项机会成本保留。

正常封锁的收益只来自实际替代供货收入、合资格出口/通行费、合作国或控制权，不读取敌国V。`data/round6_scenarios.json`定义隔断竞争者通道→买方固定采购计划改买封锁者另一线路的同种子对照场景，显式同时扣自身行动损耗和被切断的Phi；这是正式引擎待执行的场景契约，不是已跑通的对战成绩。


Combat_r按本tick**实际射击发生的攻击源区与实际被射击目标区的并集**置1（同区一次；未执行/拒绝命令不计），周期除10形成07的Combat。bombard的Support冲击只落实际目标区对当前控制者的支持度，每区每周期一次；攻击者信用每国每周期一次，不落旁观第三方分区。目标已经毁坏但对可见有效设施继续射击仍付自身损耗，不对不存在目标产生新功绩。

### `rift_era/rules/04_technology_tree.md`

#### 完整科技目录与研发规则规范

本目录定义 12 条主干（v1.3 新增 AI）、6 个研究阶、123 个可选研究节点、7 个 AI 能力里程碑、2 个互斥制度组及全部显式前置（机器可读事实源为 [`data/technology.json`](data/technology.json)，科技落地激活规则见 [`data/scoring.json`](data/scoring.json)）。表内解锁的是能力、配方或制度选项，不是凭空生成的工厂和装备。

##### 研发流程与组织制度（`AR-027`、`AR-037` 闭式规范）

1. **前置校验与严格项目绑定（零无项目空转、零跨项目溢出，`AR-027`、`AR-037`）**：
   - 启动研究必须满足目标科技 $u$ 的全部 `requires_all` 前置，并满足非空 `requires_any` 中的至少一个前置。
   - **项目绑定与多实验室并发语义（`AR-027`、`AR-037`）**：
     - 正式空间规范中，每条实验室产线（`P075/P076/P077/P079/P102`）独立绑定一个有效在研科技焦点 `line_project[f, l] = u`（允许不同实验室同时攻关不同科技项目，绑定同一项目 $u$ 的多条产线按下方公式汇总）；无空间原型（`prototype/sim.py`）简化为每国单主焦点 `n.project` 加并发后台工程验证槽 `n.background`。
     - 当产出 `research_points` 的实验室产线（`P075, P076, P077, P079, P102`）未绑定有效在研项目（`project is None`）时，该产线处于待机状态（**产出 `0` 研究点，不消耗实验耗材，严禁无项目空转囤积通用研究点**）。**特例豁免**：`P117 数据工程` 产出的是精标数据 `curated_data`（计入 $D_{\text{cur}}^{\text{human}}$）而非 `research_points`，因此**不受 `project is None` 待机限制，在无在研科技项目时照常运行**。
   - **结项溢出清零**：当在研项目 $u$ 累计理论点达到所需成本 $\text{Cost}_{\text{RP}}(u)$ 时，当周期立即完成理论阶段（转入工程验证或直接解锁），**当周期超出的尾数研究点严格清零（`overflow = 0`），绝不结转或挪用至任何其他科技项目**。
2. **多线并行递减与自主实验室（`R11`）混合汇总公式**：
   - 选择研究地点、项目和实验室，实际消耗人员、耗材与电力产生定向研究点（`S2` 工程实验室 `P076` 与 `S3` 计算实验室 `P077/P079` 要求至少 `60%` 劳动单位来自工程师/科研人员池，由 `R02 技术教育` 学院培养）。
   - 设同一项目 $u$ 投入 $N$ 条常规实验室产线（`P075/P076/P077/P079`，单线当步产出分别为 $y_1, \dots, y_N$；注意 `P078` 是电子厂制造高密度计算设备的工业配方，不属于实验室产线）与 $M$ 条 `R11` 自主实验室产线（`P102`，单线产出 $z_1, \dots, z_M$，不受 $N^\alpha$ 递减），则该项目当周期汇总基础研究点 $\text{RP}_{\text{base}}$ 的闭式公式为：
     $$\text{RP}_{\text{base}} = \begin{cases} N^{\alpha - 1}\sum_{i=1}^{N} y_i + \sum_{j=1}^{M} z_j, & N \ge 1 \\ \sum_{j=1}^{M} z_j, & N = 0 \end{cases}$$
     其中N为该国该项目本tick**所有Hub实际参与的常规产线总数**，全局只应用一次N^(alpha-1)，不得按Hub分别乘后再加。默认alpha=.75；仅在R05+C02均解锁、全部参与Hub联网且总数≤4时alpha=.92。超过4个Hub则整个项目回到.75，不再把额外Hub按单Hub另算；暂停/零产出线不计N。自主实验室P102仍按目录例外单独求和。

3. **成本折减与速度乘子的正交叠加上下界（与 `03` 谍报/保密规则严格统一）**：
   - **理论点成本折减公式**（各项折减按乘法合成，保底为基准成本的 `25%`）：
     $$\text{Cost}_{\text{RP}}(u) = \max\!\Big(0.25\,\text{RP}_0(\tau),\; \text{RP}_0(\tau) \cdot (1 - 0.50\,\mathbb{I}[\text{R06许可}]) \cdot (1 - 0.15\,\mathbb{I}[\text{open贸易伙伴溢出}]) \cdot (1 - 0.20\,\mathbb{I}[\text{S03网络窃密}]) \cdot (1 + 1.00\,\mathbb{I}[\text{来源国施行R12}])\Big)$$
     （注：网络科技窃密折扣 `-20%` 由 `S03 网络渗透` 对敌方研究所发起科技窃密成功触发；`S06 战略欺骗` 为假目标伪装科技，不提供研发折扣）。
   - **单周期有效研究点增速公式**：
     $$\Delta\text{RP}(u) = \text{RP}_{\text{base}} \cdot M_{\text{sec}}(\text{mode}) \cdot (1 + 0.02\,\text{Cap}\cdot s_r) \cdot (1 + 0.50\,\mathbb{I}[\text{C11量子模块} \land \tau \in \{5,6\}]) \cdot (1 + 0.15\,\mathbb{I}[\text{N11在轨平台} \land u \in \{\text{N11,N12,I12,E12}\} ])$$
     其中保密档位乘子（与 `03_warfare_diplomacy_intelligence.md` 完全一致）：$M_{\text{sec}}(\text{open}) = 1.10$，$M_{\text{sec}}(\text{standard}) = 1.00$，$M_{\text{sec}}(\text{classified}) = 0.90$；`classified` 模式**额外增加 `20%` 实验室运维现金经费支出**，对外隐匿在研科技 ID，且**免疫普通S03窃密；仅敌方C12在目标枢纽未升级S05时可读取项目ID，不能直接获取研究点**（S07只有防御韧性，没有零日破解）。
4. **实体工程验证槽位、人力电力占用与断供重做**：
   - 完成理论点数后转入实体工程验证阶段：验证时该线不能同时理论研究或运行P117，劳动/电/包只计一次；每条已建成的实验室产线（涵盖 `S1..S5` 内的 `P075/P076/P077/P079/P102`）均提供 **`1` 个并发工程验证槽位**，可用于验证 `1..5` 阶科技；而 **`6` 阶科技验证（消耗 `P101 突破验证包`）必须在建有 `R09` 大科学装置（`S5` 前沿综合设施 + 持续供电 `40.0 elec/cycle`）的枢纽验证槽位中进行**。
   - 在验证持续的 $T_{\text{val}}(\tau)$ 个周期内，每个验证周期固定占用该实验室 **`2.0` 单位工程师人力 + `2.0` 单位 `B2` 级电力**，并匀速消耗 `validation_amount / validation_cycles` 单位对应阶验证包。验证完成后知识归国家永久持有。
5. **中断、迁移、异地容灾（`R01/R08`）与开放科学联盟（`R10`）托管账本**：
   - **中断与容灾**：主动暂停/切换项目或迁址默认损耗 `25%` 未结理论点，验证期断供（缺验证包、工程师或电）重做损耗 `50%` 已验周期；解锁 `R01 实验方法` 后分别降至 **`5%` 与 `10%`**。未配置备份的研究所被炸毁或沦陷时损失 `70%` 未结理论点与 `100%` 在途验证；解锁 `R08 分布式创新` 并在异地部署备份计算/通信设备后，保全 **`90%` 理论点与 `75%` 验证进度**。
   - **开放科学联盟（`R10`）目标成本与退出重算规则**：缔结 `R10` 合资协议的成员国集合 $\mathcal{M}_{\text{act}}$ 对 5–6 阶共同项目 $u$ 投入的 $\Delta\text{RP}$ 记入联盟托管账本 `JointRP[alliance_id, u]`，其联合立项的目标理论点成本取当前在约守约成员国的最低折后成本：
     $$\text{Cost}_{\text{RP}}^{\text{joint}}(u) = \min_{m \in \mathcal{M}_{\text{act}}} \text{Cost}_{\text{RP},m}(u)$$
     若留存成员为空则注销共享项目，RP归零；成员退出/换制度在P1先处理，P6只按有效成员投点。若某成员国中途退出、切换至 `R12` 或违约，该国立即从 $\mathcal{M}_{\text{act}}$ 移除并丧失对该共享项目的一切进度求偿权，守约留存国保留已累积的 `JointRP`，并在当周期末按留存成员国集合 $\mathcal{M}_{\text{act}}'$ **动态重算 $\text{Cost}_{\text{RP}}^{\text{joint}}(u)$**；当 `JointRP` 达到当前 $\text{Cost}_{\text{RP}}^{\text{joint}}(u)$ 时，所有实际贡献占比 $\ge \text{合资约定份额} \times 80\%$（按留存成员约定份额归一化）的守约成员国同步完成理论阶段并进入各自国内工程验证。

##### 路线选择

- 多个项目可以并行，但共用人员、实验室、供电和供应链，不能把同一个人计入多处。
- 知识通常不互斥；同一产线模式、装备配置或研发制度在同一时刻只能选一个。
- 进口试验包、设备和中间件是合法路线，不要求为了研究一个节点先国产所有投入。
- 获取成品不等于获得制造知识；获得许可不等于已经具备量产能力。
- 完成科技不默认给所有旧设施和旧装备添加效果，改造需要实际物资与停机。
- 成熟芯片可以支撑大部分工业和自动化路线；先进芯片提供另一组高密度与高端选项。
- 前置只表示知识关系；配方还会形成额外的实物供应关系，须同时查看工业目录。

##### 目录事实源

以下表从 data/technology.json 生成。层级表示研究成本档位，不是全局时代锁；一阶节点也可能依赖另一条主干的一阶节点。

<!-- BEGIN GENERATED TECHNOLOGY -->

##### 研究成本表

| 阶 | 理论点 | 验证投入 | 验证周期 |
| --- | --- | --- | --- |
| 1 | 80 | 实验耗材 × 4 | 4 |
| 2 | 240 | 标准试验包 × 8 | 8 |
| 3 | 720 | 精密试验包 × 16 | 16 |
| 4 | 2160 | 系统试验包 × 32 | 32 |
| 5 | 6480 | 前沿试验包 × 48 | 48 |
| 6 | 19440 | 突破验证包 × 64 | 64 |

##### 材料与制造

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| I01 | 1 | 合金冶炼 | BASE | — | 合金材料与高强度结构；解锁合金配方 |
| I02 | 1 | 工业化学 | BASE | — | 高纯化学品；农业、芯片与医疗的共同前置 |
| I03 | 2 | 精密制造 | I01 + C01 | — | 精密部件；精密试验包；高精度生产线 |
| I04 | 2 | 复合材料 | I02 | — | 轻质复合材料；降低部分装备质量，但维修依赖专用材料 |
| I05 | 3 | 自动化装配 | I03 + C03 | — | 自动化模块；自动化产线架构 |
| I06 | 3 | 洁净制造 | I02 + I03 | — | 超净基材；先进制程的材料前置 |
| I07 | 4 | 柔性制造 | I05 + C06 | — | 柔性产线；缩短转产停机，牺牲专用线峰值效率 |
| I08 | 4 | 闭环回收 | I04 + I05 | — | 高回收率废钢、废铜配方；不能回收已消耗的能源和物资 |
| I09 | 5 | 高温合金 | I06 + E08 | — | 高温合金配方 P080；S5 前沿综合设施、快堆、可复用运载器与高超声速机体的共同材料 |
| I10 | 5 | 增材制造 | I07 + C05 | — | 增材产线模式 additive：任意配方零换线等待、单位劳动 0.5，但耗电 1.6 倍、产能 0.9；按件计费的计算与自动化模块装机 |
| I11 | 6 | 超构材料 | I09 + I04 | C08 / N06 | 超构材料配方 P081；电子战、天基监视与定向能装备的减重/隐身改装件来源 |
| I12 | 6 | 分子级制造 | I10 + I11 | C11 / A11 | 仅在 S5 设施生效：P013/P016/P087 投入减少 30%、次品率归零；每条产线常驻 ai_core×1，断电即全线报废在制品 |

##### 能源与电网

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| E01 | 1 | 高效热机 | BASE | — | 高效燃料发电；动力车辆与远洋动力的前置 |
| E02 | 1 | 电网工程 | BASE | — | 跨区域输电、变电与容量规划；实际损耗仍按距离结算 |
| E03 | 2 | 可再生能源 | E02 + I02 | — | 风光设备和风光电站；出力随地区天气变化 |
| E04 | 2 | 储能电化学 | I02 + E02 | — | 电池；储能设施；使用寿命与循环损耗 |
| E05 | 3 | 核能工程 | E02 + I03 | — | 核燃料组件、反应堆模块与核电站；持续冷却和维护需求 |
| E06 | 3 | 氢能系统 | E03 + E04 | — | 氢载能体；将电力转成可运输库存，往返损耗明确存在 |
| E07 | 4 | 智能电网 | E04 + C06 | — | 跨区储能调度、需求响应与负荷优先级；不能突破线路物理容量 |
| E08 | 4 | 高温工艺 | I06 | E05 / E06 | 工业热源接入模式；降低指定工艺的燃料消耗，需要稳定热源 |
| E09 | 5 | 超导输电 | E07 + I09 | — | 超导线材配方 P082；超导走廊线损 0.2%/10 格、单回 240 电/周期，但须持续供冷（每 10 格每周期 2 电），断冷即失超停运 5 周期 |
| E10 | 5 | 第四代裂变 | E05 + I09 | — | 快堆发电配方 P083：燃料消耗降至 40%、冷却水降至 25%，可沿海或干旱区建设；乏燃料可再处理但计入国际核查透明度 |
| E11 | 6 | 可控聚变 | E09 + E10 | C10 / C11 | 聚变燃料 P084、聚变堆模块 P085、聚变发电 P086；单堆 80 电/周期，启动需外部供电 400 电，等离子体失稳停堆 10 周期 |
| E12 | 6 | 洲际能源互联 | E09 | L10 / N11 | 跨洲海底超导直流走廊（单段 ≤ 60 格，造价 superconductor×40）；跨国电力合同按实际潮流自动结算，跨洲线损封顶 8% |

##### 计算与信息

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| C01 | 1 | 测量仪器 | BASE | — | 传感器；工程计量；生产质量监测 |
| C02 | 1 | 数字通信 | BASE | — | 通信设备、骨干网与数字中继 |
| C03 | 2 | 基础半导体 | I02 + C01 | — | 成熟芯片；系统试验包；多数工业控制可用成熟芯片完成 |
| C04 | 3 | 先进制程 | C03 + I06 | — | 先进芯片；高密度计算与高端装备选项 |
| C05 | 3 | 计算集群 | C03 + C02 | — | 计算设备、数据中心与本地计算服务 |
| C06 | 3 | 工业控制网络 | C02 + C03 | — | 控制模块；跨厂排程与遥测；断网时保留本地已下发计划 |
| C07 | 4 | 自主系统 | C05 + I05 | — | 无人平台控制与任务级自治；依赖实际装机和传感器 |
| C08 | 4 | 融合感知 | C05 + N06 | — | 融合地面与轨道观测；改善观测质量，不直接揭示隐藏真值 |
| C09 | 5 | 光子计算 | C04 + I06 | — | 光子芯片配方 P087；量子模块、天基监视与分子级制造的前置部件 |
| C10 | 5 | 智能调度系统 | C05 + C07 | — | 智能核心配方 P088；装 ai_core 的枢纽：换线停机 −50%、条件触发式持续计划（库存/价格/电网阈值），但成为网络攻击优先目标 |
| C11 | 6 | 量子计算 | C09 + R07 | — | 量子模块配方 P089；计算实验室装 quantum_module 后研究点 ×1.5（仅 5–6 阶项目） |
| C12 | 6 | 密码分析 | C11 | S04 / S03 | 对未部署 S05 的国家：可读取其 classified 项目 ID 与外交草案（q=0.60，延迟 2 窗口）；每次读取有 15% 被对方 S04 发现并归因 |

##### 农业与生命保障

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| A01 | 1 | 水利农学 | BASE | — | 灌溉与农业用水调度；可在有限水资源下选择作物保障策略 |
| A02 | 1 | 合成肥料 | I02 | — | 肥料；提高土地单位产出，增加化工和能源依赖 |
| A03 | 2 | 农业机械 | A01 + L02 | — | 机械化农业配方；以燃料和设备替代部分农业劳动力 |
| A04 | 2 | 基础制药 | I02 + C01 | — | 药品与基础医疗供应链 |
| A05 | 3 | 控制环境农业 | A02 + C06 | — | 受控环境农场；减少天气与土地约束，增加电力依赖 |
| A06 | 3 | 生物工程 | A04 + C03 | — | 生物路线基础化学品；粮食和工业原料之间出现竞争 |
| A07 | 4 | 精确农业 | A03 + C08 | — | 农业遥测与精确投入模式；收益依赖有效观测覆盖 |
| A08 | 4 | 精密医疗 | A06 + C04 | — | 精密医疗用品；高技能人口与复杂装备维护需求 |
| A09 | 5 | 合成蛋白 | A06 + I02 | — | 合成食品P090，不需耕地与天气、耗电8；theta<=.30无多样性折扣，theta>.30按02/07线性封顶，全合成份额上限.70。 |
| A10 | 5 | 基因编辑作物 | A06 + A07 | — | P028/P029 产出 +40%；同一流域单一品种占比 >60% 时，天气冲击振幅 +30%（以韧性换产量） |
| A11 | 6 | 再生医学 | A08 + C10 | — | 基因治疗配方 P091；配给后劳动参与率 +0.05、人口自然减员 −30%，治疗包每周期按人口消耗 |
| A12 | 6 | 闭环生态城市 | A05 + A09 | V04 | 受控农场 + 合成蛋白城市水回收 90%、食品自给不受天气影响；设施维护欠账 >20% 时整城生态链崩溃 3 周期 |

##### 建设与物流

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| L01 | 1 | 土木工程 | BASE | — | 工业基础设施、加固节点和大型设施地基 |
| L02 | 1 | 动力车辆 | E01 | — | 运输车辆；道路机动物流 |
| L03 | 2 | 铁路体系 | L01 + I01 | — | 机车、铁路与编组调度；高运量但依赖固定线路 |
| L04 | 2 | 港航工程 | L01 + I01 | — | 港口与货船；海峡、港口和护航成为运输约束 |
| L05 | 3 | 航空物流 | L02 + N03 | — | 运输机与空运；高成本、低运量但跨越地面阻断 |
| L06 | 3 | 大型地形工程 | L01 + I03 | — | 运河、隧道与水利工程；改变路线和上下游条件 |
| L07 | 4 | 自动物流 | L03 + C07 | — | 自动仓储与跨运输方式调度；依赖控制设备与通信 |
| L08 | 4 | 模块化建造 | L06 + I05 | — | 预制结构模块；将部分现场工期转移到工厂和运输环节 |
| L09 | 5 | 磁浮干线 | L03 + E09 | — | 磁浮轨道模块配方 P092；铁路走廊升级为磁浮：时速 ×3、容量 ×1.5、每格每周期耗电 1.5，停电即停运 |
| L10 | 5 | 深海工程 | L04 + N05 | — | 海上平台与海底管缆：解锁海域分区离岸 G2 油气采掘、海底输电/输水；平台对潜航与精确打击极度暴露 |
| L11 | 6 | 全域自动物流 | L07 + C10 | — | 多模态全网自动路由：走廊有效利用率 +25%，跨国转运自动清关（须对方签过境合同）；遭网络攻击时整网回退人工调度 3 周期 |
| L12 | 6 | 巨构工程 | L06 + L08 + I11 | — | 跨海峡大桥/海底隧道（≤ 8 格，120 周期）与人工岛（新增 1 个陆地分区，240 周期）；工地是战争中的高价值目标 |

##### 地面作战与保障

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| G01 | 1 | 战术通信 | C02 | — | 编队通信与任务式指挥；必须配备通信设备 |
| G02 | 1 | 军事后勤 | L02 | — | 补给车辆、野战仓库和维修组织 |
| G03 | 2 | 装甲工程 | I01 + L02 | — | 装甲底盘与装甲编队 |
| G04 | 2 | 间接火力 | I03 + G01 | — | 火力组件与支援平台；射程不能替代侦察和补给 |
| G05 | 3 | 战场雷达 | C03 + G01 | — | 雷达模块与探测节点；主动探测会形成可观测信号 |
| G06 | 3 | 精确制导 | G04 + C03 | — | 制导模块与精确弹药；依赖高质量目标信息 |
| G07 | 4 | 协同作战 | G05 + C06 | — | 跨编队目标共享与协同行动；受通信容量和情报时效限制 |
| G08 | 4 | 无人地面系统 | G03 + C07 | — | 无人地面平台；减少部分人员需求，增加电子与维修依赖 |
| G09 | 5 | 电子战 | G05 + C08 | S02 | 电子战模块配方 P093；编队装 ew_module：敌方对其 q_track ×0.6、对方精确制导命中 −35%；开机即在 4 区内暴露 |
| G10 | 5 | 集群作战 | G08 + C10 | — | 集群作战单元配方 P094；集群无需士气、对 ew_module 极敏感（被干扰时战力 ×0.4） |
| G11 | 6 | 定向能防御 | G09 + E09 | — | 定向能P095；常规火力.5电/tick，另每套每周期至多1次拦截（预约5电），概率60%，电不足按比例折减；见03。 |
| G12 | 6 | 全域联合指挥 | G07 + G10 | N12 / C11 | 多战区联合条令：编队任务跨战区接力、补给源自动切换；指挥枢纽被毁或断网时全部联合条令冻结 2 窗口 |

##### 海空与轨道

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| N01 | 1 | 船体工程 | L01 | — | 船体；运输船与军用舰艇的共同基础 |
| N02 | 1 | 轻量结构 | I01 | — | 轻量结构件；航空与轨道平台的基础 |
| N03 | 2 | 航空工程 | N02 + I03 | — | 航空机体与有人航空平台 |
| N04 | 2 | 远洋动力 | N01 + E01 | — | 舰船动力组件；远洋运输与舰队 |
| N05 | 3 | 潜航工程 | N04 + E04 | — | 潜航平台；续航、隐蔽与维护之间的选择 |
| N06 | 3 | 轨道工程 | N03 + C02 | — | 轨道组件、发射任务与基础轨道节点 |
| N07 | 4 | 无人航空 | N03 + C07 | — | 无人航空平台；有限自主能力与链路依赖 |
| N08 | 4 | 轨道服务网络 | N06 + C08 | — | 多节点通信、遥感和气象服务；覆盖不是无限，节点需要替换 |
| N09 | 5 | 可复用运载 | N06 + I09 | — | 可复用运载器配方 P096；卫星发射推进剂 −70%，每具可复用 20 次，每次翻修耗 superalloy×0.5 |
| N10 | 5 | 高超声速 | N03 + I09 | — | 高超声速机体 P097 与高超声速弹 P098；突破常规防空（仅 G11 可拦截），单发命中可毁 S1–S3 设施 1 条产线 |
| N11 | 6 | 轨道工业平台 | N08 + N09 | — | 轨道平台配方 P099；在轨 S5 产线：P081/P087 产出 +50%，原料与成品必须经运载器往返（每次 orbital 槽位占用 1 周期） |
| N12 | 6 | 天基监视与反卫星 | N08 + C08 + G09 | — | 至少8星时本国陆海观测q=.90；公共轨道扩至48位，新位需N12；反卫星hypersonic_missile1+guidance_module1，命中.8，碎片同层剩余寿命-30%，见03。 |

##### 科研与组织

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| R01 | 1 | 实验方法 | BASE | — | 研究项目管理与可复用实验记录；减少中断造成的进度损失 |
| R02 | 1 | 技术教育 | BASE | — | 工程师与研究人员培训；人口仍需实际投入时间完成训练 |
| R03 | 2 | 工程试验 | R01 + I03 | — | 工程实验室配方；提高研究产出并消耗精密试验资源 |
| R04 | 2 | 计量标准 | R01 + C01 | — | 标准化零部件与供应商认证；专用高效产线架构 |
| R05 | 3 | 研发组织 | R02 + C02 | — | 同项目全国常规实验室统一N^alpha递减；与C02并用且全部参与Hub联网、数量≤4时alpha=.92，否则全项目.75；不得按Hub分别汇总规避。 |
| R06 | 3 | 技术转化 | R03 + R04 | — | 标准化技术许可和工程包交付；许可不直接赋予量产能力 |
| R07 | 4 | 计算研发 | R05 + C05 | — | 计算实验室；提高理论研究速度，不能免除实体工程验证 |
| R08 | 4 | 分布式创新 | R06 + C06 | — | 分布式研究备份和跨区验证；需要通信与冗余设施 |
| R09 | 5 | 大科学装置 | R05 + R07 | — | 突破验证包配方 P101；6 阶验证只能在建有大科学装置（S5 + 持续 40 电/周期）的枢纽进行 |
| R10 | 5 | 开放科学联盟 | R06 + R08 | — | 多国共建大科学装置（合资份额 = 研究出资份额），成员按份额共享 5–6 阶理论点；退出或违约丧失全部共享进度 |
| R11 | 6 | 自主科研 | R09 + C10 | C11 | 自主实验室配方 P102（45 研究点/周期）；自主实验室研究点不受 N^α 递减但每座常驻 ai_core×2 |
| R12 | 6 | 技术封锁体系 | R08 + S05 | — | 本国 open 档失效；他国通过 R06 许可、情报或逆向获得本国科技的成本 +100%；与 R10 互斥 |

##### 网络与安全

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| S01 | 1 | 信息安全 | C02 | — | 加密模块配方 P103；枢纽装 crypto_module 后其通信与库存观测对他国情报 q 上限 0.5 |
| S02 | 2 | 信号情报 | S01 + C03 | — | 监听站（S1 公共槽位 + communication_equipment×2）：被动截收 6 区内他国通信，取得调动意图 q=0.55，不产生雷达暴露 |
| S03 | 3 | 网络攻防 | S02 + C05 | — | 网络作战套件配方 P104；可攻击他国 C06/C10/E07/L07/L11 系统使其回退人工 1–5 窗口；每次行动 25% 被归因（信用 −0.05） |
| S04 | 3 | 反情报 | S02 + G01 | — | 识别 S06 伪装信号与 S03 渗透：发现率 +40%，发现后可公开归因并取得对等制裁合同的不可抗力豁免 |
| S05 | 4 | 后量子密码 | S03 + C04 | — | 全部 crypto_module 升级（每枢纽 chip×2）后免疫 C12；未升级枢纽仍暴露 |
| S06 | 4 | 战略欺骗 | S04 + C08 | — | 在他国观测中投放虚假编队/库存/工地（每窗口 ≤ 4 个，耗 cyber_suite×0.1）；被 S04 识破时信用 −0.03 |
| S07 | 5 | 关键基础设施韧性 | S05 + E07 + C06 | — | 受网络攻击影响时长 −75%；可预设孤岛模式（自动断网自治，期间失去 C10/L11 加成） |
| S08 | 6 | 体系对抗 | S07 + S06 | C12 / G12 | 对单一目标国同时发起网络+电子战+欺骗：冻结其全部条件触发计划 1 窗口；每 40 周期限 1 次，必然归因（信用 −0.10，全体城邦胁迫惩罚） |

##### 环境与气候

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| V01 | 1 | 环境监测 | C01 | — | 外国未控分区污染、跨国污染溯源与全球累积排放距临界点余量由 ±40% 区间变为精确读数（本国受控区污染默认精确可见） |
| V02 | 2 | 污染治理 | V01 + I02 | — | 土壤修复剂配方 P105；每周期投放 remediation_agent×1（1000 mU）使分区污染衰减由自然 −2.0%/周期额外加速 +2.0%（总衰减 −4.0%/周期），且足额投放当周期 Q_sec 污染惩罚减半（×0.50） |
| V03 | 2 | 海水淡化 | V01 + E02 | — | 海水淡化配方 P106（临海，耗电 6 产水 6）；把能源转化为水，打破内陆流域上下游约束 |
| V04 | 3 | 城市水循环 | V03 + A05 | — | 城市用水回收 60%；回收厂停电时该城用水需求瞬时恢复 100% |
| V05 | 3 | 碳捕集 | V02 + E01 | — | 碳捕集机组P107；适用runtime_rules全部10个排放配方；实装后排放-80%，火电净出力-15%，重工额外1.5电/周期，断供CCS无效。 |
| V06 | 4 | 气候模型 | V01 + C05 + N06 | — | 本国全部分区 6 周期确定性天气预报；全球累积排放 → 天气波动的响应曲线公开可见 |
| V07 | 5 | 生态修复 | V02 + A01 + L06 | — | 尾矿区与退化地逐步恢复：关停采掘场 120 周期后 biomass/water 再生率恢复 50% |
| V08 | 6 | 区域气候干预 | V06 + V07 | N11 / E11 | 改变目标分区及下风向 3 区降水/风光系数 ±15%（持续 60 周期，冷却 120 周期）；波及他国须预先签约，否则视为敌对行为 |

##### 金融与制度

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| F01 | 1 | 现代会计 | BASE | — | 税收征管效率 +10%；欠薪与破产预警提前 2 周期给出；v1.3：允许本国 6 家国家公司上市，单家最多出售 49% 股份（一级市场募资入国库） |
| F02 | 2 | 中央银行 | F01 + R04 | — | 央行利率0–20%/年（F06最低-1%）；发行≤全球本币存量2%/周期；国债上限max(1000,2*近20周期税收合计)，不足期补0。票息max(0,i+s)/10000每周期；期限20/50/100。 |
| F03 | 2 | 商品交易所 | F01 + C02 | — | 在集合竞价之外开设远期合约（交割 ≥ 10 周期，保证金 20%），违约自动扣押保证金并计入信用；v1.3：开放证券二级市场（每周期一次全球股票集合竞价），允许融资（保证金 50%、维持 30%）与融券 |
| F04 | 3 | 主权基金 | F02 + F03 | — | 经对方允许可收购他国设施产权份额（单设施 ≤ 49%），分红按 P7 自动结算；战时可被对方冻结 |
| F05 | 3 | 社会保障 | F02 + A04 | — | 社保需求0.05*平民人口*min(3,CPI/CPI0)，按实付率s_soc给支持度+4*s_soc-8*(1-s_soc)；不另作波动减半或欠薪延期。 |
| F06 | 4 | 国际清算体系 | F04 + C06 | — | 本币可作为合同结算货币，收 0.5% 清算费；可冻结对手方在本体系内余额（信用 −0.20，对等扣押权）；v1.3：成为储备货币的国家基准利率下限降 1 个百分点；他国可持有本币作为外汇储备 |
| F07 | 5 | 指令计划体系 | F05 + C10 | — | 国有产线跨枢纽直接调拨（仍需物流），免集合竞价摩擦；民用品产出 −15%，地方支持度上限 850 mU；与 F08 互斥 |
| F08 | 5 | 开放市场体系 | F03 + F06 | — | 本国全部枢纽集合竞价手续费 −50%、外资可直接建厂（产权自动分账）；本国对设施的强制调度权降至 50%；与 F07 互斥 |

##### 人工智能

| ID | 阶 | 科技 | 全部前置 | 任一前置 | 解锁与作用 |
| --- | --- | --- | --- | --- | --- |
| AI01 | 2 | 机器学习 | C03 | — | G1 加速器 P108（chip ×4）与数据中心 P109（S3，50 台，每台算力 1.0、耗电 2）；数据工程 P117（原始数据 → 精标数据）；本国算力 compute = Σ 在线加速器算力 |
| AI02 | 3 | 大规模训练 | AI01 + E04 | — | 训练运行：每周期累计算力，受数据约束 φ = min(1, D_eff/(20√C))^0.5；完成时 Cap = 10·log10(1 + C_eff/1000) × Algo；可沿基座模型继续训练；与 C04/C09 组合解锁 G2/G3 加速器（P115/P116）与数据中心（P118/P119）；AI04–AI10 开始按 Cap 判定 |
| AI03 | 3 | 对齐研究 | AI01 + R03 | — | 对齐投入：A += 对齐算力 + 5 × 对齐工程师劳动（付工程师工资）；Align = 10·log10(1 + A/500)；每周期失控概率 p = clip(k·max(0, Cap − Align), 0, 1)；未研究 AI03 时不能投入对齐，Align = 0 |
| AI04 | 能力 Cap≥5 | 研究辅助部署 | AI02 | — | 研究部署权限：研究点 ×(1 + 0.02·Cap·s_r)，s_r = min(1, 研究推理算力 / (0.05 × 基础研究点))；允许在推理服务市场出售服务 |
| AI05 | 能力 Cap≥10 | 高效架构 | AI04 | — | 算法突破：Algo +0.15 |
| AI06 | 能力 Cap≥15 | 生产自动化部署 | AI05 | — | 生产部署权限：每 1 单位推理算力替代 0.02·Cap 个工人，替代量不超过该产线劳动的 50% |
| AI07 | 能力 Cap≥20 | 金融智能部署 | AI06 | — | 金融部署权限：证券与外汇手续费、滑点下降 min(50%, 1.5%·Cap·s_f)，s_f = min(1, 金融算力/20)；获得下次集合竞价 NPC 净买量估计，误差标准差 = max(\|真值\|, 1000) × max(0.05, 1 − Cap/40) |
| AI08 | 能力 Cap≥25 | 自我改进训练 | AI07 | — | 算法突破：Algo +0.15 |
| AI09 | 能力 Cap≥30 | 网络作战部署 | AI08 | — | 网络部署权限：S 线攻防强度 + (Cap/10) × min(1, 网络算力/10) |
| AI10 | 能力 Cap≥35 | 前沿模型 | AI09 | — | 算法突破：Algo +0.15；生产部署替代上限 50% → 60%；失控概率系数 0.002 → 0.003（前沿风险）；模型权重成为可被窃取/授权的战略资产 |

##### 互斥制度组

| 组 | 名称 | 成员 | 施行与切换规则 |
| --- | --- | --- | --- |
| science_doctrine | 科学开放制度 | R10 / R12 | 两者都可研究，同一时刻只能施行一个；切换需 40 周期制度过渡，期间两者效果都不生效且已共享的联盟进度按退出处理 |
| economic_doctrine | 经济体制 | F07 / F08 | 两者都可研究，同一时刻只能施行一个；切换需 60 周期过渡，期间地方支持度每周期 −5 mU |

“能力 Cap≥x”行是能力里程碑：不消耗理论点与验证包，模型能力 Cap 首次达到阈值且前置已满足时自动解锁，规则见下文“AI 科技线”。

完整依赖图源文件：[technology_tree.mmd](diagrams/technology_tree.mmd)。实线表示必要前置，虚线表示任一前置。

<!-- END GENERATED TECHNOLOGY -->

##### 18 项非配方系统科技与环境/农业/高温工程（`AR-028`）定量语义表

除直接解锁 `data/industry.json` 配方与产线模式的 46 项科技外，其余 18 项系统/工程/指挥/组织科技及 `V01–V08 / A10 / A12 / E08` 均要求明确的实物部署条件（零免费全局光环，跨子系统按有界乘法叠加，**单项投入消耗折扣保底下限统一为 `40%`**）：

| 科技 ID | 实物装机/建设前提 | 定量机制语义（闭式定义） |
|---|---|---|
| `A01` 水利农学 | 在公共设施槽安装 `install_system(system_id="reservoir")` | 单站供水 `40.0`/周期；按02显式蓄水守恒，本流域每座已安装reservoir将降水波动偏离 $|W_r^{\text{weather}} - 1|$ 压缩 `35%`，同流域建成 `2` 座时压缩达上限 **70%**（$\gamma_{\text{res}}(b) = \min(0.70,\, 0.35\,N_{\text{res},b})$），且旱季补水严格从水库显式蓄水池 `ResStorage_b(c) ∈ [0, 200.0*N_res]`（`mU` 账本）支取，蓄水耗尽时不再凭空造水（来水、存取水精确算法见02，不等于原型全国天气乘子） |
| `A07` 精确农业 | 农场装 `sensor×1` 且具 `C08` 遥测覆盖 | `P029/P030` 耗水与肥料降低 **25%**，恶劣天气保底系数提高 `+0.15` |
| `A10` 基因编辑作物 | 农场切换为 `gene_edited` 品种模式 | `P028/P029` 产出 **`+40%`**；当同一流域 $b$ 内启用 `gene_edited` 模式的农场产线占比 $> 60\%$ 时，天气不良冲击 $(1 - W_r^{\text{weather}})$ 振幅放大 **`+30%`（`×1.30`）** |
| `A12` + `V04` 水循环与生态城 | `V04` 城市水循环 / `A12` 闭环生态城 | 工业/农业配方耗水受全局 **40% 单项消耗保底下限**约束（$\text{water\_mult} \ge 0.40$）；城市生活净取水系数在 `V04` 下为 `0.40`（回收 `60%`），在 `A12` 闭环生态城（需 `A05+A09+V04` 齐备且维护欠账 $\le 20\%$）下为 `0.10`（回收 `90%`），回收设施停电或 `A12` 欠账 $> 20\%$ 时瞬时退回 `1.00` |
| `C08` 融合感知 | 指挥枢纽装 `computing_equipment×1` | 融合雷达、侦察与卫星流，外部目标数量估计误差区间收窄 **55%**，轨迹延长 `+10 tick` |
| `E02` 电网工程 | 铺设跨区高压输电走廊 | 单回容量 `60` 电/周期（双回 `120`），距离线损 `1.5% / 10 格`（封顶 `35%`） |
| `E07` 智能电网 | 变电枢纽装 `control_module×1` | 输电距离线损降至 **`0.9% / 10 格`**；解锁连通网内 `E04` 电池跨区自动削峰填谷与 `6` 档负荷响应 |
| `E08` 高温工艺 | 同城运行核电(`P073/P083`)或氢能(`P074`)且产线装 `basic_parts×2` | **热源容量硬预算**：同枢纽每 **`5.0` 电/周期** 的核电或氢能实际发电出力，可为 **`1` 条** 重工业产线提供高温工艺热源（即 `1` 座额定 **`20` 电的 `P073` 核电站最多支撑 `4` 条**高温产线，`1` 座额定 **`30` 电的 `P083` 快堆最多支撑 `6` 条**）；获热源支撑的 `P001, P002, P004, P005, P066, P067` 耗煤降低 **50%**，`P008, P014` 耗电降低 **20%**，超出热源容量的产线按常规能耗运行 |
| `G01` 战术通信 | 编队配 `communication_equipment×1` | 野战电台延迟压缩至 `1 tick / 3 跳`；撤退重装遗弃率由 `20%` 降至 **`8%`** |
| `G02` 军事后勤 | 野战补给站或维修车队（`vehicle×2`） | 陆地有效补给半径由 `2` 跳扩至 **`5` 跳**；前线车辆装甲战损现地抢修速度 **+100%** |
| `G07` 协同作战 | 同战区多兵种编队在网且配电台/传感 | 共享最高追踪精度 `0.92 × max(q_track)`，多兵种联合作战伤害乘以 **`1.20×`** |
| `L01` 土木工程 | 消耗对应钢材/水泥施工 | 解锁 `S2–S4` 工业地基、`G2` 深采矿场、`G2` 高速公路、港口、机场及 `1–3` 级防御工事 |
| `L06` 大型地形工程 | 满足 L1 地峡/山脉几何与重建材 | 解锁地峡运河（`<= 3` 格，`60` 周期）、穿山隧道（`<= 4` 格，`45` 周期）与流域调水大坝 |
| `L07` 自动物流 | 枢纽货站装 `automation_module×2 + communication_equipment×1` | 跨模态中转吞吐提升 **3 倍**（`120 → 360`/周期），装卸人工降 **70%**，阻断后 `1 tick` 自动改道 |
| `N08` 轨道服务网络 | 在轨维持 `>= 3` 颗 `satellite` + 地面测控计算设备 | 全球海外零通信延迟（`0 tick`）、全洋面持续监测（晴天 `q = 0.80`）及提前 `3` 周期外生气象场预报 |
| `R01` 实验方法 | 实验室启用标准记录规程 | 暂停/迁址未结理论点损耗由 `25%` 降至 **`5%`**，验证断供重做损耗由 `50%` 降至 **`10%`** |
| `R02` 技术教育 | 建设技术学院（`S1` 公共槽位） | 普工→技工 `6` 周期、技工→工程师 `12` 周期（效率为基础学徒制 `20` 周期的 `3.3` 倍） |
| `R05` 研发组织 | 科研院联网（需 `C02` 连通） | 多实验室并行幂指数由 $N^{0.75}$ 升至 **$N^{0.92}$**，允许跨最多 `4` 座枢纽协同攻关 |
| `R06` 技术转化 | 签署许可合同并交付工程包 | 被许可方获理论研究点 **50% 一次性折减**（验证不减）；许可方享对方投产规模 `50%` 的 $U^{\text{tech}}$ 计分 |
| `R08` 分布式创新 | 异地备份中心装计算与通信设备 | 主研究所损毁或沦陷时，**90% 理论点与 75% 在途验证进度**于次周期无缝切换至备份城 |
| `V01` 环境监测 | 分区环境监测站装 `sensor×1` | 本国实控分区污染存量 $\text{Poll}_r(c)$ 默认对本国 `100%` 精确可见；研究 `V01` 并装机后，额外解锁对**境外非控分区精确污染存量**、跨界河流/下风向污染归因通量以及全球累积排放距离气候临界点 $E_{\text{crit}}$ 余量的精确观测（与 `data/technology.json`、`02`、`03` 完全一致） |
| `V02` 污染治理 | 生产并投放 `P105` (`remediation_agent`) | 分区污染基础自然衰减率统一为 **`-2.0%/周期`（`0.98 × Poll`）**；研究 `V02` 后，分区每周期投放 `remediation_agent×1`（`1000 mU`）使污染衰减率额外 **`+2.0%/周期`**（总衰减率 **`-4.0%/周期` = `0.96 × Poll`**），且当周期足额投放 $\ge 1000\text{ mU}$ 时该区 $Q_{\text{sec},r}$ 的污染扣减项减半（**`×0.50`**，不足 `1000 mU` 按比例折减，严禁以 `1 mU` 微量投放清零全部存量惩罚） |
| `V05` 碳捕集 | 排放源加装 `P107` (`carbon_capture_unit×1`) | 适用于全部 `C21` 排放源（火电 `P070/P071/P111` 与重化工业源 `P001/P002/P005/P006/P007/P066/P067`，数值见runtime_rules.json）：单线加装 `carbon_capture_unit×1` 后当步污染排放 **`-80%`**；代价为火电厂（`P070/P071/P111`）净发电出力 **`-15%`**，重化工业源每周期额外消耗 **`1.5` 电（`B3` 级）** |
| `V06/V07/V08` 气候响应与干预 | `V06` 气候模型 / `V08` 区域气候干预 | 全球累积净排放按 $E_{\text{cum}}(c+1) = 0.99\,E_{\text{cum}}(c) + \sum_r \text{NetEmit}_r(c)$ 演化，放大全图天气 AR(1) 扰动标准差：$\sigma_W(c) = \sigma_W^0 \cdot \big(1 + 0.50\min(1.0, E_{\text{cum}}(c)/E_{\text{crit}})\big)$，临界排放常数 **`E_crit = 50,000`** 污染单位（`50,000,000 mU`）。`V06` 提前 `6` 周期（`60 tick`）输出外生基准气象序列，并按当前已知 $E_{\text{cum}}(c)$ 给出内生标准差包络（不泄露他国未来秘密排产）。`V08` 指令每次持续 `60` 周期（冷却 `120` 周期），每周期耗 `remediation_agent×2 + 10.0 B3电`，使目标区降水/风光系数 `+15%`（或 `-15%`）、沿地图生成器固定盛行风向 `wind_dir[r]` 的下风向 `3` 区反向 `-15%`（或 `+15%`）；多国叠加时单区总偏移截断于 `[-25%, +25%]`；若波及未签约他国分区，立即扣减发起国 $\text{Credit}_p - 0.10$ |

##### v1.1 扩增节点的定量语义

`I09–I12、E09–E12、C09–C12、A09–A12、L09–L12、G09–G12、N09–N12、R09–R12` 及新主干 `S01–S08、V01–V08、F01–F08` 的装机前提、定量效果与新增脆弱性，直接写在上方生成表的“解锁与作用”列及 [03 高阶军政规范](03_warfare_diplomacy_intelligence.md) 中，机器可读事实源为 [`data/technology.json`](data/technology.json)。

- 5 阶验证需要前沿试验包（`P100`，前置 `R07`）。
- 6 阶验证需要突破验证包（`P101`，前置 `R09`），并且只能在建有大科学装置（`S5` + 持续 `40` 电/周期）的枢纽进行。
- 全树理论点约 `545,600`，一局内无法全部完成。
- 互斥制度组可以都研究，但同一时刻只能施行一个。

---

##### AI 科技线（v1.3，特殊机制；`AR-024`、`AR-025`、`AR-026` 闭式规范）

来源：用户 2026-11-03 11:16「科技树添加 AI 相关，AI 科技是特殊机制」与 11:24「制作完整的电力相关和ai相关机制」；历史背景见 [提案 H §4、§7](proposals/H-v13-population-finance-forex-ai.md) 与 [0012](decisions/0012_v13_population_finance_forex_ai.md)（若与本章冲突以本章为准）。

**特殊机制定义**：AI 主干只有 `AI01–AI03` 走普通理论点与工程验证；`AI04–AI10` 是**能力里程碑**（`data/technology.json` 的 `capability_milestones` 数组，`"unlock": "capability"`），不消耗理论点和验证包。

| ID | 类型 | 解锁条件 | 名称 | 作用 |
|---|---|---|---|---|
| AI01 | 研究（2 阶） | C03 | 机器学习 | G1 加速器 P108、数据中心 P109、数据工程 P117；算力池 |
| AI02 | 研究（3 阶） | AI01 + E04 | 大规模训练 | 训练运行；与 C04/C09 组合解锁 G2/G3 加速器与数据中心；开始判定里程碑 |
| AI03 | 研究（3 阶） | AI01 + R03 | 对齐研究 | 对齐投入（未研究时 Align = 0） |
| AI04 | 部署许可 | Cap ≥ 5，AI02 | 研究辅助部署 | 研究推理部署；可出售推理服务；合成数据 C14 |
| AI05 | 算法突破 | Cap ≥ 10，AI04 | 高效架构 | Algo +0.15 |
| AI06 | 部署许可 | Cap ≥ 15，AI05 | 生产自动化部署 | 推理算力替代产线劳动；智能电网算力部署 C15 |
| AI07 | 部署许可 | Cap ≥ 20，AI06 | 金融智能部署 | 降手续费与滑点；NPC 订单流信号；市场效率 C16 |
| AI08 | 算法突破 | Cap ≥ 25，AI07 | 自我改进训练 | Algo +0.15 |
| AI09 | 部署许可 | Cap ≥ 30，AI08 | 网络作战部署 | S 线攻防强度加成；情报融合 C18；无人作战 C19 |
| AI10 | 前沿 | Cap ≥ 35，AI09 | 前沿模型 | Algo +0.15；生产替代上限 60%；失控系数 0.003 |

###### 1. 芯片、加速器代际与四步无环算力-电力结算时序（`AR-024`）

| 代际 | 物品 | 配方 | 前置 | 投入 | 每台算力 | 每台满载耗电（电/周期） | 数据中心配方 |
|---|---|---|---|---|---:|---:|---|
| G1 | `accelerator` | `P108`（电子厂 S2） | `AI01` | `chip × 4` | 1.0 | 2.0 | `P109`：装 50 台 → 额定算力 50，满载耗电 100 |
| G2 | `accelerator_g2` | `P115`（电子厂 S3） | `AI02 + C04` | `advanced_chip × 4 + precision_parts × 1` | 3.0 | 3.0 | `P118`：装 50 台 → 额定算力 150，满载耗电 150 |
| G3 | `accelerator_g3` | `P116`（电子厂 S4/S5） | `AI02 + C09` | `photonic_chip × 2 + advanced_chip × 2` | 8.0 | 3.0 | `P119`：装 50 台 → 额定算力 400，满载耗电 150 |

- **寿命与折旧（定额线性耗尽，非指数衰减，`AR-026`）**：一座数据中心只装一种代际（初始装机 $N_{\text{installed}}(d) = 50$ 台，健康度初值 $h_d(0) = 1.000$）。在线加速器寿命固定为 **`400` 周期**，每周期末健康度按初始额定装机的 **`1/400 = 0.0025` 定额线性扣减**（即每座数据中心每周期固定损耗 $50 \times \frac{1}{400} = 0.125\text{ 台} = 125\text{ mU}$，按每批次原始安装量折旧）：
  $$h_d(c+1) = \max\!\left(0.0,\; h_d(c) - \frac{1}{400}\right), \quad N_{\text{online}}(d, c) = N_{\text{installed}}(d) \cdot h_d(c)$$
  未经补装的 `50` 台加速器在运行满 `400` 周期时**恰好线性耗尽至 `0` 台**（绝非按剩余存量比例的指数衰减）；维护欠账时可用率再乘以 $\alpha_{\text{avail}}$。
- **四步无环算力-电力结算时序（彻底消除算力、电力、劳动与电价同周期代数环，`AR-024`）**：
  1. **`P1` 额定算力核定与统一分配预算（与 `06` 指令原子校验严格对齐）**：
     - 各数据中心根据期初在线加速器台数核定单站可用算力 $\bar{C}(d) = c_{\text{unit}}(d) \cdot N_{\text{online}}(d, c) \cdot \alpha_{\text{avail}}(d)$，汇总得本国**额定可用总算力** $\bar{C}_p = \sum_{d \in \mathcal{D}_p} \bar{C}(d)$；
     - 玩家通过 `ai_deploy` 指令提交全部 8 项算力分配：
       $$A_{\text{B4}} = a_{\text{res}} + a_{\text{prod}} + a_{\text{fin}} + a_{\text{cyber}} + a_{\text{mkt}} + a_{\text{grid}} + a_{\text{align}}, \quad A_{\text{B5}} = a_{\text{train}}$$
       **局地指令校验与存量缩减**：上述a、A_B4/A_B5均带命令hub_id下标。每个Hub的Cbar[h]=sum_{d in h}Cbar[d]，新预算sum_k a[h,k]>Cbar[h]即ERR_CAPACITY_EXCEEDED；未知科技项非0即ERR_TECH_LOCKED。旧预算因本地战损/折旧超额时只在该Hub等比缩减；全国Cbar_p是观测汇总，不能为一个缺电或无设备的Hub抵账。
  2. **逐Hub算力预算**：ai/deploy与ai/train都必须指定hub_id；预算只使用该Hub本地DC，不能用全国G3替断网G1供电。每Hub先按G3→G2→G1分配B4，再用剩余容量分配B5，同代际按H决平；各项有效部署按该Hub实际B4满足率同比缩减。不同Hub不能平均供电后把失联算力挪用至高价值目标。
  3. **局地部署**：res/prod只作用该Hub实验室/产线；fin/cyber/mkt可通过在线C02骨干网或N08通信提供全国服务，离线则只有本地作用且不可出售外地服务。训练每国一任务、绑定Hub，跨Hub迁移按取消保存50%检查点处理。所有DC本地按任务能效申报B4/B5电，未分配任务不耗电；劳动仍按装机DC运行份额占用。P3实供电决定当拍实际compute，不能按全国单一比例二次分配。
  4. **`P3..P7` 下游单向消费与 `C15` 跨周期滞后（无逆向自举环）**：
     - **智能电网算力（`C15`）滞后 `1` 周期生效（与 `data/coupling.json` `lag: "1 周期"` 严格对齐）**：第 $c$ 周期 `P3` 电网调度使用的线损与强迫停运折减系数，严格读取**上一周期末已结算冻结的 $a_{\text{grid}}^{\text{eff}}(c-1)$**，绝不回头修改当步 `P3` 已完成的电力出清；
     - `AI06` 生产自动化算力 $a_{\text{prod}}^{\text{eff}}(c)$ 仅减免目标工业产线当步最多 `50%`（`AI10` 后 `60%`）的普工/技工需求与对应工资支出（`C17`），**被替代的工人当周期直接转入失业池 $U_p$，不可在同一周期内回头调入电站或数据中心充当自举运行人力**。

###### 2. 数据要素、防套利授权水印与模型复制变换（`AR-025`）

1. **三类数据账本严格分离（防止合成数据套娃自举与重复买数刷量）**：
   - **原始数据存量 $D_{\text{raw}}$**：每周期自然生成 $0.02 P + 0.1 N_{\text{inst}}$（$P$ 为人口单位，$N_{\text{inst}}$ 为装有 `sensor` 或 `control_module` 的在线产线数），每周期末衰减 `0.2%`。
   - **人工精标数据 $D_{\text{cur}}^{\text{human}}$ 与合成数据 $D_{\text{syn}}$ 分离账本（`C14`）**：
     - 配方 `P117 数据工程`（需 `AI01`，`S2` 实验室，耗劳动 `4`、电 `2`）每批次从 $D_{\text{raw}}$ 消耗 `5.0` 单位，产出 **`5.0` 单位人工精标数据计入 $D_{\text{cur}}^{\text{human}}$**（不衰减）；
     - 若持有 `AI04`，`P117` 额外免费生成 $5.0 \times \min(0.50, 0.02\,\text{Cap})$ 单位合成数据，**单独计入合成数据账本 $D_{\text{syn}}$（严禁混入 $D_{\text{cur}}^{\text{human}}$ 形成指数自举）**。
   - **按来源国去重的授权数据水印账本 `D_lic_from[buyer, seller]`（原型近似另见11）**：
     - 外交数据授权合同仅能授权卖方本国自主生产的**人工精标数据 $D_{\text{cur}}^{\text{human}}[\text{seller}]$**（严禁转售或再授权从第三国买来的授权数据 $D_{\text{lic}}$ 或合成数据 $D_{\text{syn}}$）；
     - 买方对每个来源国 $s$ 维护独立高水位账本（每对国家数据授权冷却 `100` 周期）：每次与来源国 $s$ 达成数据授权时，按 **`50%` 授权份额**更新高水位：
       $$D_{\text{lic\_from}}[b, s] \leftarrow \max\!\big(D_{\text{lic\_from}}[b, s],\; 0.50 \cdot D_{\text{cur}}^{\text{human}}[s]\big), \quad D_{\text{lic}}[b] = \sum_{s \neq b} D_{\text{lic\_from}}[b, s]$$
       彻底杜绝同一批数据反复授权累加！
   - **总有效训练数据 $D_{\text{eff}}$ 闭式方程（授权数据按 `0.80` 有效系数折算，与 [`prototype/sim.py`](prototype/sim.py) 第 363 行一致）**：
     $$D_{\text{eff}} = D_{\text{cur}}^{\text{human}} + 0.30\,D_{\text{raw}} + 0.80\,D_{\text{lic}} + 0.50\,\min\!\big(D_{\text{syn}},\; D_{\text{cur}}^{\text{human}}\big)$$
     观测面板附带展示数据质量指标 $q_D = D_{\text{cur}}^{\text{human}} / \max(1.0, D_{\text{cur}}^{\text{human}} + D_{\text{raw}} + D_{\text{syn}})$。
2. **模型权重授权与窃取的统一变换公式（正文正式规范）**：
   - 每个已完成模型版本记录 `(model_id, C_raw, C_eff, owner, created_cycle)`。当前能力由模型有效训练量 $C_{\text{eff}}$ 与持有国自身当前算法乘子 $\text{Algo}_{\text{holder}}$ 共同决定：
     $$\text{Cap}(C_{\text{eff}}, \text{Algo}_{\text{holder}}) = 10\log_{10}\!\left(1 + \frac{C_{\text{eff}}}{1000.0}\right) \times \text{Algo}_{\text{holder}}$$
   - 当模型通过外交授权（折扣系数 $\gamma = 0.60$）或情报窃取/失控外泄（`S03` 成功或失控事件 `kind=3`，折扣系数 $\gamma = 0.70$）复制给接收国 $b$ 时，副本的有效训练量 $C_{\text{eff}}^{\text{copy}}$ 与原始累计算力锚点 $C_{\text{raw}}^{\text{copy}}$ **直接对源模型 $C_{\text{eff}}^{\text{src}}$ 按幂次折算**（不掺入买卖双方不同的 $\text{Algo}$ 比值）：
     $$C_{\text{eff}}^{\text{copy}} = 1000.0 \times \left[\left(1 + \frac{C_{\text{eff}}^{\text{src}}}{1000.0}\right)^{\gamma} - 1\right], \quad C_{\text{raw}}^{\text{copy}} = C_{\text{eff}}^{\text{copy}}$$
     **验证实例**：当卖方 $C_{\text{eff}}^{\text{src}} = 10000.0, \text{Algo}_{\text{src}} = 1.45$、买方 $\text{Algo}_b = 1.00$、授权折扣 $\gamma = 0.60$ 时，买方获得的副本有效训练量精确为 $C_{\text{eff}}^{\text{copy}} = 1000 \times (11^{0.60} - 1) = \mathbf{3215.3691}$（部署能力 $\text{Cap}_b = 6.2484 \times \text{Algo}_b$），为闭式算术测试值，原型只验证其相同子公式。

###### 3. 同数据存量下分批训练等价律、取消检查点与对齐事故闭合（`AR-026`）

1. **同数据存量下分批训练等价律（消除同 $D_{\text{eff}}$ 拆短跑刷 $\phi$ 漏洞）**：
   - 训练任务（需 `AI02`）：`{alloc, cycles, max_price, base_model}`，最短持续 `5` 周期。运行期间每周期累加实际到账训练算力 $C_{\text{run}} \mathrel{+}= a_{\text{train}}^{\text{eff}}$。
   - **基座总原始算力追踪**：每个模型记录沿基座链累积的总原始训练算力 $C_{\text{raw,base}}$（从零训练时 $C_{\text{raw,base}} = 0, C_{\text{eff,base}} = 0$）。当本次训练积累 $C_{\text{run}} > 0$ 时，新模型的累积总原始算力为 $C_{\text{raw}} = C_{\text{raw,base}} + C_{\text{run}}$，所需匹配数据量与数据效率 $\phi$ **严格基于累积总原始算力 $C_{\text{raw}}$ 与结项时刻有效数据存量 $D_{\text{eff}}$ 计算**：
     $$D_{\text{req}}(C_{\text{raw}}) = 20.0\sqrt{C_{\text{raw}}}, \quad \phi(C_{\text{raw}}, D_{\text{eff}}) = \begin{cases} 0, & C_{\text{raw}} = 0 \\ \min\!\left(1.0,\; \sqrt{\frac{D_{\text{eff}}}{20.0\sqrt{C_{\text{raw}}}}}\right), & C_{\text{raw}} > 0 \end{cases}$$
   - **新模型有效训练量 $C_{\text{eff}}$ 闭式结算**：
     $$C_{\text{eff}} = \max\!\Big(C_{\text{eff,base}},\; C_{\text{eff,base}} + \big(\phi(C_{\text{raw}}, D_{\text{eff}})\cdot C_{\text{raw}} - \phi(C_{\text{raw,base}}, D_{\text{eff}})\cdot C_{\text{raw,base}}\big)\Big)$$
     **适用域与数学性质**：**在有效数据存量 $D_{\text{eff}}$ 恒定的条件下**，将 $1000$ 算力拆成两次 $500$ 连续训练，第一次得 $C_{\text{eff}}^{(1)} = \phi(500, D_{\text{eff}})\cdot 500$，第二次沿该基座训练后得 $C_{\text{eff}}^{(2)} = \phi(1000, D_{\text{eff}})\cdot 1000$，与一次性运行 $1000$ 算力的结果恒等（消除了在固定数据存量下靠拆短跑压低分母 $\sqrt{C_{\text{run}}}$ 刷高 $\phi$ 的漏洞）；而当玩家在后续周期积累了更高的 $D_{\text{eff}}(c_2) > D_{\text{eff}}(c_1)$ 后再启动下一阶段基座续训时，续训增量按结项时的新数据存量 $D_{\text{eff}}(c_2)$ 评估（属于先扩充数据再训练的正常跨期策略收益）。
   - **主动取消保存检查点**：若玩家在运行中途主动取消训练（或因崩溃中断），已投入算力的 `50%`（$0.50\,C_{\text{run}}$）自动保存为一个检查点模型版本（按 $C_{\text{raw}} = C_{\text{raw,base}} + 0.50\,C_{\text{run}}$ 结算 $C_{\text{eff}}$），剩余 `50%` 算力损耗清零。
2. **基于状态谓词的里程碑永久解锁规则**：
   - 在每周期 `P7` 阶段，设本国当前拥有的最高模型能力为 $\text{Cap}_{\max} = \max_{m \in \text{models}_p} \text{Cap}(m)$。引擎按编号升序检查 `AI04..AI10`：只要里程碑 $M_k$ 的前置已解锁且 $\text{Cap}_{\max} \ge \theta_k$，即解锁 $M_k$（**同一周期内最多解锁 `1` 个算法突破里程碑 `AI05/AI08/AI10`**，不发生同步递归跳级；若单次训练直接跨越多档里程碑，剩余达标里程碑在后续周期依次自动解锁，绝不卡死）。
   - **永久解锁不回退**：能力里程碑代表已掌握的工程与制度范式，一旦解锁即永久保留在 `unlocked_techs` 中；后续若因事故导致模型 $C_{\text{eff}}$ 受损，部署效果按受损后实时 $\text{Cap}$ 计算，但已解锁的里程碑资格不回退。
3. **对齐投入、工资支付、概率截断与金融失控资金守恒**：
   - **对齐累计与工资（需 `AI03`）**：每周期对齐累计量 $A \mathrel{+}= a_{\text{align}}^{\text{eff}} + 5.0 \times L_{\text{align,eng}}$，其中投入对齐研究的工程师人力 $L_{\text{align,eng}}$ 从本国工程师池扣减并**由国库按当前工程师工资率足额支付工资**（国库无现金时不可雇佣对齐工程师）。对齐水平 $\text{Align} = 10\log_{10}(1 + A/500.0)$。
   - **失控概率截断**：每周期失控事故概率严格截断在 $[0, 1]$ 内：
     $$p_{\text{inc}} = \text{clip}\!\big(k_{\text{inc}} \cdot \max(0.0,\, \text{Cap} - \text{Align}),\; 0.0,\; 1.0\big), \quad k_{\text{inc}} = \begin{cases} 0.002, & \text{未解锁 AI10} \\ 0.003, & \text{已解锁 AI10} \end{cases}$$
   - **四类失控事件的确定性守恒结算**（发生事故时由流 `(match_seed, "ai_incident", cycle, nation)` 等概率四选一）：
     1. **部署停摆**：未来 `10` 周期全部推理/运营部署（`res, prod, fin, cyber, mkt, grid`）强制失效归零；
     2. **训练/模型退化**：若当前有在途训练运行，其已累计 $C_{\text{run}}$ 扣减 `-10%`；若无在途训练，本国最高模型 $C_{\text{eff}}$ 与 $C_{\text{raw}}$ 同步扣减 `-10%`；
     3. **金融闪崩滑点亏损（股权守恒 + 现金/外储/赤字三级扣付）**：算法乌龙指令引发异常高频对倒，本国国库直接支付相当于**本国所持全部股票总市值 `5%` 的现金滑点罚金**（折算为 RU 划入全球央池 `WorldClearPool`：先扣减本国国库现金 `money`，不足部分按当期汇率扣减外汇储备 `reserves`，仍不足记同币事故应付款；只把实付现金贷记世界池，不允许负Treasury或虚构池收入，见11§2），而各公司总股本与股东持股张数保持 `1,000,000` 股不变；
     4. **模型权重外泄**：由同一随机流在其余存活大国中均匀抽取一国，免费获得本国当前最高模型的 `70%` 能力副本（按 $\gamma = 0.70$ 对 $C_{\text{eff}}^{\text{src}}$ 幂次复制公式生成）。

###### 4. 部署分配、推理服务市场与 NPC 订单流信号（`AR-009`）

- **每周期算力分配**：对每个Hub h独立检查sum_k a[h,k]≤Cbar[h]（含该Hub训练预算）；全国求和只作观测，不能借异地闲置容量通过本地超配校验。
- **研究部署（`AI04`）**：研究点乘以 $(1 + 0.02\,\text{Cap}\cdot s_r)$，$s_r = \min\big(1.0,\ (a_{\text{res}}^{\text{eff}} + q_{\text{buy}}) / \max(1.0, 0.05 \cdot \text{RP}_{\text{base}})\big)$。
- **生产部署（`AI06`）**：可替代产线普工/技工劳动 $= \min(0.02\,\text{Cap}\cdot a_{\text{prod}}^{\text{eff}},\ \eta_{\max} \times \text{产线额定劳动})$（$\eta_{\max} = 0.50$，`AI10` 后 $0.60$）。
- **金融部署（`AI07`）与非退化订单流噪声**：
  - 证券与外汇交易手续费及滑点降幅为 $\min(50\%,\ 1.5\%\cdot \text{Cap}\cdot s_f)$，其中 $s_f = \min(1.0,\ a_{\text{fin}}^{\text{eff}}/20.0)$；
  - 同时在下一次集合竞价前获得 NPC 净买量 $Q_{\text{npc}}$ 的带噪估计值 $\hat{Q}_{\text{npc}} = Q_{\text{npc}} + \varepsilon$，其中高斯噪声 $\varepsilon \sim \mathcal{N}(0, \sigma^2)$ 的标准差引入 **`1000 mU`（`1.0` 单位）保底基数**（防止 $Q_{\text{npc}} = 0$ 时标准差退化为 `0` 泄露精确零值）：
    $$\sigma = \max\!\big(|Q_{\text{npc}}|,\; 1000\text{ mU}\big) \times \max\!\left(0.05,\; 1.0 - \frac{\text{Cap}}{40.0}\right)$$
- **网络部署（`AI09`）**：S 线攻防强度 $+(\text{Cap}/10.0)\cdot \min(1.0,\ a_{\text{cyber}}^{\text{eff}}/10.0)$，并激活 `C18` 情报融合与 `C19` 无人作战加成。
- **智能电网部署（`AI06 + C15`，滞后 `1` 周期生效）**：$s_g(c) = \min\big(1.0,\ a_{\text{grid}}^{\text{eff}}(c-1) / \max(1.0, 0.01 \times \text{上一周期电网峰值负荷})\big)$，使本国第 $c$ 周期输电距离线损与机组强迫停运率各乘以 $(1 - \min(0.30, 0.01\,\text{Cap}(c-1)\cdot s_g(c)))$。
- **推理服务市场**：
  - 持有 `AI04` 的国家可挂出推理服务报价 `(qty, price_RU)`，每单位服务每周期占用 `1.0` 单位 `B4` 算力（$a_{\text{mkt}}^{\text{eff}}$）。
  - 国家买单先于 NPC 需求撮合（按买方出价降序，平局按 `SHA256` 种子哈希决胜）；随后全球 NPC 需求 $S_{\text{npc}}(c) = 50\,(1 + c/720)$（保留价 $\bar p = 0.5\,\text{Cap}_s\text{ RU}$）按“报价 / ($\text{Cap}_s / 10$)”升序成交。
  - 推理服务只有外国或全球NPC实际消费、实付且用于非敌对任务的部分按w_cat[compute]生成一次07末端出口凭证；NPC采购量受其真实RU现金和卖方有效market算力约束，购买当期完成外部民用推理，不再出售；同一服务只一次出口回执。转售/对倒、军事/敌对用途不生成凭证。

###### 5. 出口管制与系统耦合（0013，规范）

- **出口管制**：国家可对 `accelerator / accelerator_g2 / accelerator_g3 / advanced_chip / photonic_chip` 及 AI 推理服务、模型权重授权、数据授权向指定国家集合设出口管制。中立城邦转口泄漏率为 `10%/周期`（签约支付补偿封堵后降为 `0`；纯经济原型以被管制国从世界市场进口加价 `+50%/每个掌握 C04 的管制国` 作为转口摩擦替身）。
- **AI 相关系统耦合汇总**（详见 [10_system_coupling.md](10_system_coupling.md)）：`C07`（进口芯片汇率传导）、`C14`（合成数据折算与上限）、`C15`（智能电网降线损与停运）、`C16`（金融智能压缩市场动量噪声）、`C17`（AI 替代劳动降工资成本）、`C18`（AI 情报误差收窄）、`C19`（AI 无人作战火力加成）、`C20`（AI 提振现金利润与企业税）、`C26`（交战期高端芯片与加速器自动禁运）。

##### 路线示例

- **成熟工业路线**：合金、精密制造、成熟芯片、工业控制、自动化装配，建立可维护的制造与物流体系；无需先取得先进制程。
- **能源出口路线**：电网、可再生能源、储能、氢能，利用地区资源建立跨境电力或载能体贸易；需要考虑天气、线路和转化损耗。
- **海运贸易路线**：土木、港航、船体和远洋动力，建设港口与货船；后续可投入护航、通信或库存保障。
- **AI 路线（v1.3）**：成熟芯片 → 机器学习 → 储能与大规模训练，配套电网、数据工程与对齐；以算力、数据和电力换取研究、生产与金融部署加成，并承担失控与出口管制风险。
- **高端技术路线**：精密与洁净制造、先进制程、计算与工程研究，形成先进设备与知识优势；供应链和能源要求更高。
- **受限条件路线**：基础工业、农业、成熟设备与进口中间件，减少高端链条暴露。

##### Round 4 补充边界

- 加速器补装按批次维护独立安装日期/剩余寿命，不可给旧芯片重置400周期；当DC有空位才允许装新整台，退役残片不作为可出售整机。允许健康度小数代表可用算力，不等于仓库可以出半台整机。
- 有效算法与里程碑判定在周期末冻结当前Cap，升序检查，最多1个算法突破；本次提升Algo的效果从次周期生效，不同拍递归解锁。
- 出租服务必须绑定实际模型与卖方已分配market算力，买方use权限仍由买方科技检查；服务消耗当期即失效，不能入库或再售。只有research/production按同Hub服务调用增加相应部署；finance/cyber的付费服务使用卖方Cap与买方权限中较低可用效果，不同时复制为买方永久模型。
- 原型与本章的空间部署、数据来源和事故账务差异见11，不要求本轮修改原型Python。

### `rift_era/rules/05_industry_system.md`

#### 工业系统规则与完整初始目录

状态：**`rift_era_rules_r9`（r6 冻结后按决策0014、0015、0016修订，机器可读事实源为 [`data/industry.json`](data/industry.json)）**。历史提案推导见 [proposals/BA-world-init-extraction-and-macroeconomy.md](proposals/BA-world-init-extraction-and-macroeconomy.md) 与 [proposals/B-tech-modifiers-factory-ops-and-power-grid.md](proposals/B-tech-modifiers-factory-ops-and-power-grid.md)（若与本章或 `data/industry.json` 冲突，以 `data/industry.json` 与本章为准）。

##### 地点、库存与生产

所有库存属于具体地点及所有者。工厂只能使用已经交付且有使用权的物资。货币不替代原料，购买不等于到货，研究完成不等于设备已经安装。

一个生产周期固定为 10 tick（2 个决策窗口），单局时长 2,880 周期（28,800 tick）。配方数量表示一条基准产线每周期的投入与产出，电力表示该周期需要的能量配额，劳动力表示当期占用的劳动单位（人口按 `0.65` 劳动参与率提供劳动单位，主要国家初始194平民对应126.1活跃劳动单位，6军职不重复参加生产）。

给定配方投入 a、产出 b、基准耗电 p、基准劳动 w，产线模式给出容量 c、单位耗电系数 f_p 和单位劳动系数 f_w。产线每 tick 按最高 `c / 10` 周期当量推进分步批量 `Δx_tick`，同时受本地期初可用库存 `available`、P3 阶段实分电量、可用劳动、设备可用率 $\alpha_{\text{avail}}$ 和出库仓容约束。消耗 `a * Δx_tick`，耗电 `(p * f_p) * Δx_tick`，占用劳动 `(w * f_w) * Δx_tick`；等级 2–3 的精密/芯片/传感器/航空轨道配方在未加装 `C01` 传感器质检时承受 `6%` 次品损耗（加装 `sensor × 1` 后恢复 `100%` 良率）。当步产出统一写入 `next_available` 缓冲区，在当步末提交后于下一 tick 起可供下游产线、运输或下一市场窗口使用，不得在同 tick 内跨产线串联级联。

所有数量与进度统一使用整数毫单位（按11任意精度规范）（`1 标准单位 = 1,000 mU`，对应 `quantity_precision = 0.001`）记账，未满最小精度的进度保留在产线内，不通过反复舍入创造物资。整机需要累积满 `1,000 mU`（1 个完整单位）后才转入 `next_available`；未完成部分留在产线，切换配方时未满 1 台的半成品进度报废。每座枢纽基础公共仓容为 `300` 单位（可扩建仓库模块每次 `+500`），满仓自动限产（r9：同拍剩余公共仓容先分配给非采掘制造产线，余量再分配给采掘场，且 `industry/plant_toggle` 亦可关停/恢复采掘场）；超储粮食品每周期自然损耗 `1.5%`。

##### 设施、模块化建设与维护欠账

设施外壳、配方和产线模式分别检查。建造 `S2/S3/S4` 外壳须先掌握 `L01 土木工程`（允许进口装机组件）。掌握 `L08 模块化建造` 后，可用 `structure_module` 按 `1 : (steel×1 + cement×1.5)` 替代至多 `50%` 现场结构钢材与水泥，最高缩短 **35% 现场工期**。

表中的 installed 是产线装机一次性消耗，不是每个周期重新消耗。设施外壳建设材料与装机材料分别计费，不能将同一份设备同时安装在两条线上。S4 是高密度双线设施，不是研究四阶科技的强制前置；它节约城市建设槽位，但造价和依赖更高。

产线模式只适用于数据中列出的制造厂类，不给农场、电站或实验室直接套用制造倍率。模式变化需要装机物资和停机，已有设备不能在换线时复制。更换配方但不换模式按该模式的转产周期停机（解锁 `R04 计量标准` 后专用线转产由 `8` 周期缩至 `6` 周期）；跨厂类转产不允许通过一次配方切换完成。

每 `20` 周期强制结算一次设施维护物资。库存不足导致的欠缴比例累加为欠账期数 $D_{\text{maint}}$，设备可用率按 $\alpha_{\text{avail}} = \max(0.20,\, 1 - 0.30\,D_{\text{maint}})$ 线性下降；当 $D_{\text{maint}} \ge 2.0$ 时每周期触发 $8\% \times D_{\text{maint}}$ 概率的故障停产（停机 `4` 周期）。须补齐历史欠账的 `1.20×` 维护件并检修 `2` 周期方可清零恢复。

##### 电力系统、六态机组状态机与无环单遍出清（`AR-015`、`AR-016`、`AR-017` 闭式规范）

电力是网络流量，研究点是项目流量，都不是可装进普通仓库的商品。单位：电量按“电·周期”（`1` 周期 = `10` tick）；每 tick 可用功率 = 周期额定值 / `10`。

###### 1. 机组参数表与六态运行状态机（`AR-015` 彻底消除冷启动-稳燃死锁与黑网死循环）

| 类型 | 配方 | 前置 | 额定（电/周期） | 每周期满发燃料/水 | 可用系数来源 | 爬坡率 $r$（额定/tick） | 最低稳燃 $x_{\min}$ | 冷启动时长 $\tau_{\text{start}}$ | 强迫停运率/周期 | 计划检修 |
|---|---|---|---:|---|---|---:|---:|---:|---:|---|
| 燃煤 | `P070` | `BASE` | 10 | `coal 2 + water 2` | 1.0 | 10% | 40% | 5 tick | 0.5% | 每 100 周期停 2 周期 |
| 燃油 | `P071` | `E01` | 12 | `fuel 2 + water 1` | 1.0 | 25% | 20% | 2 tick | 0.4% | 每 100 周期停 2 周期 |
| 燃气 | `P111` | `E01` | 14 | `natural_gas 2 + water 1` | 1.0 | 50% | 20% | 1 tick | 0.3% | 每 100 周期停 2 周期 |
| 水电 | `P112` | `E02 + L01` | 15 | — | 河流来水 $Q_r(t)$ | 100% | 0% | 1 tick | 0.2% | 每 200 周期停 2 周期 |
| 风电 | `P113` | `E03` | 8 | — | 风况 $W_r(t)$ | 跟随天气 | 0% | 0 tick | 0.1% | 无 |
| 光伏 | `P114` | `E03` | 7 | — | 日照 $S_r(t)$ | 跟随天气 | 0% | 0 tick | 0.1% | 无 |
| 风光混合 | `P072` | `E03` | 9 | — | $0.5W_r + 0.5S_r$ | 跟随天气 | 0% | 0 tick | 0.1% | 无 |
| 氢能 | `P074` | `E06` | 3 | `hydrogen 1` | 1.0 | 100% | 0% | 0 tick | 0.3% | 无 |
| 热堆核电 | `P073` | `E05` | 20 | `nuclear_fuel 0.05 + water 2` | 1.0 | 5% | 70% | 10 周期 (100 tick) | 0.2% | 每 200 周期换料停 10 周期 |
| 快堆 | `P083` | `E10` | 30 | `nuclear_fuel 0.02 + water 0.5` | 1.0 | 5% | 70% | 10 周期 (100 tick) | 0.2% | 每 300 周期停 10 周期 |
| 聚变 | `P086` | `E11` | 80 | `fusion_fuel 0.1 + water 1` | 1.0 | 10% | 50% | 10 周期 + 外部 400 电 | 1.0%（失稳停 10 周期） | 每 200 周期停 5 周期 |

1. **六态机组状态机（`OFF / STARTING / ON / TRIPPED / MAINTENANCE / SCRAM`，`AR-015` 完整闭式转移）**：
   - **`OFF`（冷停机）**：出力 $x_t = 0$，不消耗燃料与冷却水。收到开机指令或电网自动开机信号（`online = True`）时转入 `STARTING`（启动计时器设为 $\tau_{\text{start}}$；若 $\tau_{\text{start}} = 0$ 且具备燃料/水源则同步直接转入 `ON`）。
   - **`STARTING`（冷启动预热）**：在连续 $\tau_{\text{start}}$ 个 `tick` 内对外净出力为 `0`；
     - **聚变（`P086`）外部点火功率**：`P086` 在 `100 tick`（`10` 周期）冷启动期间，作为第 `B0` 级刚性负荷每 `tick` 从所在电网消耗 **`4.0` 电（即每周期 `40.0` 电，累计 `400.0` 电）**；若冷启动期间任一 `tick` 的 `B0` 供电满足率 $< 100\%$，点火中断且启动计时器归零。
     - **并网点亮直接进入有效最低稳燃水平 $x_{\min}^{\text{eff}}$（彻底消除 `0 → 5% < 70%` 死锁）**：当冷启动计时满 $\tau_{\text{start}}$ 的首个并网 `tick`（且当步 `P1` 预留的燃料、人力与冷却水比例 $\bar{x}_u(t) = \min(\alpha_{\text{avail}}(u,t),\, r_{\text{fuel}}(u,t)) \ge 0.30\,x_{\min}$），机组**直接以有效最低稳燃比例 $x_t = x_{\min}^{\text{eff}}(u,t) = x_{\min} \cdot \bar{x}_u(t)$ 并网转入 `ON` 状态**（满可用率 $\bar{x}_u = 1.0$ 下：`P070` 燃煤并网初值 $x_t = 0.40$，`P073/P083` 核电并网初值 $x_t = 0.70$，`P086` 聚变并网初值 $x_t = 0.50$）！开局 $T = 0$ 时各国初始 `P070` 燃煤电站均处于已并网 `ON` 状态（初值 $x_0 = 0.75 \in [0.40, 1.00]$）。
   - **`ON`（在网运行）有界可行区间、低可用率/断燃料脱网与排汽弃电规则（消除 `floor > ceil` 无解区间，`AR-015`）**：
     - **物理上限与低可用率/断燃料自动脱网（`ON → OFF`）**：在每 `tick` `P3a` 预检阶段，核定机组当前物理可用上限 $\bar{x}_u(t) = \min\!\big(\alpha_{\text{avail}}(u, t),\; r_{\text{fuel}}(u, t)\big) \in [0, 1]$（其中 $r_{\text{fuel}}(u, t) \in [0, 1]$ 为 `P1` 燃料预留满足率）。若燃料耗尽（$r_{\text{fuel}}(u,t) = 0$）或因维护欠账/战损导致 $\bar{x}_u(t) < 0.30 \cdot x_{\min}(u)$，机组无法维持炉膛稳燃/临界状态，**在 `P3a` 立即自动熄火转入 `OFF` 状态**（$x_t = 0$，不进入 `P3b` 调度）。
     - **保证恒非空的 `ON` 可调度出力区间 $[\,x_{\text{floor}}(t),\; x_{\text{ceil}}(t)\,]$**：当 $\bar{x}_u(t) \ge 0.30 \cdot x_{\min}(u)$ 时，机组有效最低稳燃线按可用上限等比折算为 $x_{\min}^{\text{eff}}(u, t) = x_{\min}(u) \cdot \bar{x}_u(t) \le \bar{x}_u(t)$，上下界闭式定义为：
       $$x_{\text{ceil}}(t) = \min\!\big(\bar{x}_u(t),\; x_{t-1} + r\big), \quad x_{\text{floor}}(t) = \min\!\Big(x_{\text{ceil}}(t),\; \max\!\big(x_{\min}^{\text{eff}}(u, t),\; x_{t-1} - r\big)\Big)$$
       **反例验证（`AR-015`）**：设核电机组（$x_{\min} = 0.70, r = 0.05$）上一拍出力 $x_{t-1} = 0.70$，本拍因维护欠账可用率骤降至 $\alpha_{\text{avail}} = 0.40$（$\ge 0.30 \times 0.70 = 0.21$），则 $x_{\min}^{\text{eff}} = 0.70 \times 0.40 = 0.28$，$x_{\text{ceil}}(t) = \min(0.40, 0.75) = 0.40$，$x_{\text{floor}}(t) = \min(0.40, \max(0.28, 0.65)) = \mathbf{0.40}$，可行区间为 $[0.40, 0.40]$，恒满足 $x_{\text{floor}}(t) \le x_{\text{ceil}}(t)$，绝不发生 `floor > ceil` 无解死锁！
     - 燃料与冷却水严格按实际物理发电比例 $x_t \in [x_{\text{floor}}(t), x_{\text{ceil}}(t)]$ 消耗（满发消耗 $\times x_t$）。
     - **低负荷保底稳燃与排汽弃电（`Steam Dump / Curtailment`）**：若某 `tick` 子电网实际负荷需求低于在运机组的下限 $x_{\text{floor}}(t)$，机组**绝不跳闸熄火**，而是维持在 $x_t = x_{\text{floor}}(t)$ 稳定燃烧（按 $x_{\text{floor}}(t)$ 消耗燃料），向电网输送所需电量并将多余热能通过旁路安全排空（除非玩家显式下达关机指令使其转入 `OFF`）。
   - **核能冷却泵电力/水源定量、`P3a → P3b` 无环时序、热应力消退与 `SCRAM` 保护（`P073, P083`）**：
     - **冷却泵 `B0` 定量负荷与水源锁定**：每座处于 `ON` 或 `STARTING` 状态的核电机组（`P073` 或 `P083`），其主冷却泵固定占用 **`0.50` 电/周期（`0.05` 电/tick = `50 mU/tick`）** 的本地 `B0` 第 1 优先级负荷；其冷却水需求（`P073` 每 `tick` `0.20` 水、`P083` 每 `tick` `0.05` 水）在 `P1` 阶段纳入枢纽刚性保命锁定量 `locked_subsistence[hub, "water"]` 优先锁定。
     - **`P3a` 调度前预检与 `P3b` 单遍出清（消除“供电 $\leftrightarrow$ SCRAM”同拍循环）**：
       - 在每tick进入P3b前，P3a检查本拍冷却水锁定率 $r_w(t)$ 与上一拍实际结算的泵供电满足率 $r_{\text{B0}}^{\text{pump}}(t-1)$。前拍泵未运行时不追认一次欠供；前拍泵运行且满足率小于1时，本拍立即SCRAM。该历史满足率只读，P3a不扣SOC、不回填历史；储能只有在实际供泵的那一拍经P3成交并扣SOC后，才计入该拍泵供电。
       - **正常满水与热应力消退（$r_w(t) = 1.00 \land r_{\text{B0}}^{\text{pump}}(t-1) = 1.00$）**：反应堆正常运行，且已累积的堆芯热应力按每 `tick` **`-0.01`（即每周期 `-0.10`，连续满水运行 `20` 周期 = `200 tick` 消退 `-2.00`）** 线性恢复：
         $$S_{\text{therm}}(t) = \max\!\big(0.0,\; S_{\text{therm}}(t-1) - 0.01\big)$$
       - **紧急降载窗口（$0.50 \le r_w(t) < 1.00 \land r_{\text{B0}}^{\text{pump}}(t-1) = 1.00$）**：在 `P3a` 将机组当拍出力上限强制压降至 $\bar{x}_u(t) = \min(\alpha_{\text{avail}},\, r_w(t))$（允许跟随 $x_{\min}^{\text{eff}} = 0.70\,\bar{x}_u(t)$ 降载维持在网），同时累积热应力 $S_{\text{therm}}(t) = S_{\text{therm}}(t-1) + (1.0 - r_w(t))$；
       - **紧急停堆（`SCRAM`）触发与检修重置**：一旦在 `P3a` 检出 ① $r_{\text{B0}}^{\text{pump}}(t-1) < 1.00$（上一拍冷却泵实际欠供；不接受本拍储能追补）、② $r_w(t) < 0.50$（严重断水）或 ③ $S_{\text{therm}}(t) \ge 2.00$，反应堆在 `P3a` 立即转入 `SCRAM` 状态（当拍 $x_t = 0$，不进入 `P3b` 发电栈；强制离线 `10` 周期 = `100 tick`，期满并消耗 `precision_parts × 2 + pure_chemicals × 1` 检修完成后，**热应力重置为 $S_{\text{therm}} = 0.0$** 并转入 `OFF` 状态）。
   - **`TRIPPED`（强迫停运/跳闸）与 `MAINTENANCE`（计划检修）到期返回状态**：
     - 强迫停运每周期初按种子流 `(match_seed, "outage", cycle, plant_id)` 抽取，停运率乘以 $(1 + D_{\text{maint}})$，触发后转入 `TRIPPED` 停机 $3 + \lfloor 6u \rfloor$ 周期。计划检修转入 `MAINTENANCE`，玩家可提前或推迟至多 `20` 周期（推迟超 `20` 周期后强迫停运率 `×3`）。
     - **到期状态转移**：当非黑网 `TRIPPED` 停机倒计时或 `MAINTENANCE` 检修倒计时归零时，若该机组的运行开关为 `online = True`，自动转入 **`STARTING`** 状态（重新执行 $\tau_{\text{start}}$ 预热后以 $x_{\min}^{\text{eff}}$ 并网；$\tau_{\text{start}} = 0$ 的机组直接转入 `ON`）；若玩家已将其设为 `online = False`，则转入 **`OFF`** 状态。
2. **级联停电（黑网）与 `BLACKOUT_RECOVERY` 黑启动状态机（消除恢复期二次跳闸死循环）**：
   - 每个同步子电网 $G$ 维护电网运行模式 `grid_mode ∈ {"NORMAL", "BLACKOUT_RECOVERY"}`：
   - **黑网触发（`NORMAL → BLACKOUT_RECOVERY`）**：在 `NORMAL` 模式下，若某 `tick` 子电网 $G$ 的总可调度供电能力 $< 0.70 \times (D_{\text{B0}} + D_{\text{B1}})$，触发全网低频解列：该子电网内所有当前处于 **`ON`** 状态的发电机组同步跳闸转入 `TRIPPED`（冷却 `1 tick` 后于下一 `tick` 自动转入 `STARTING`），子电网模式切换为 **`BLACKOUT_RECOVERY`**；
   - **黑启动爬坡期豁免（`BLACKOUT_RECOVERY → NORMAL`）**：在 `BLACKOUT_RECOVERY` 模式下，**暂停执行 `< 70% (B0 + B1)` 级联跳闸判定**（防止黑启动机组刚点亮又被瞬间跳闸！）。零启动时长电源（P074氢能、风光，以及已预选discharge且有SOC的E04储能）于第1tick参与供电保B0；auto为idle/charge的储能不会因黑网自动改向，随后快启水电/燃气（`1 tick` 后并网）、燃油（`2 tick` 后并网）、燃煤（`5 tick` 后以 `40%` 稳燃并网并按 `10%/tick` 爬坡）依次恢复出力；当子电网总可调度供电能力重新达到 **`>= 0.80 × (D_B0 + D_B1)`**（含 `10%` 迟滞回差）时，子电网恢复为 `NORMAL` 模式。

---

###### 2. 天气（种子化、确定性）

每个 `L2` 陆地分区 $r$ 每 `tick` 更新（`P2`），全部取自流 `(match_seed, "weather", tick, r)`，$\varepsilon \sim \mathcal{N}(0,1)$：

- 风况：$W_r(t) = \text{clip}\big(\bar W_r + 0.8\,(W_r(t-1) - \bar W_r) + 0.12\,\varepsilon_W,\ 0,\ 1\big)$；$\bar W_r \in [0.20, 0.50]$ 由地图生成器按地形给出。
- 云量：$K_r(t) = \text{clip}\big(\bar K_r + 0.7\,(K_r(t-1) - \bar K_r) + 0.15\,\varepsilon_K,\ 0,\ 1\big)$。
- 日照：一周期视为一昼夜，$\text{day}(k) = \max\big(0, \sin(\pi (k - 1)/6)\big)$，$k = t \bmod 10$（`tick 1..7` 有日照，峰值在 `tick 4`；`tick 0, 8, 9` 无日照），$S_r(t) = \text{day}(k)\cdot (1 - 0.7 K_r(t))\cdot \text{lat}_r$，纬度系数 $\text{lat}_r \in [0.6, 1.0]$。
- 河流来水：$Q_r(t) = \text{clip}(\text{实际出流}/\max(\text{基准出流},0.001),0,1.2)$（详见 [02 流域水文闭式公式](02_economy_logistics_governance.md)）。
- `N08` 提供提前 `3` 周期的外生气象场确定性预报（仅下发未来 `30 tick` 的外生气象增量，不泄露未勘探区秘密基数 $Q_r^{\text{base}}$）。

---

###### 3. 电网区域、多跳乘法线损与储能

1. **同步电网与多跳乘法线损**：
   - **电网区域**：由已建成且在运的高压走廊（`E02/E09/E12`）连通的枢纽集合构成同步电网 $G$。每 `tick` `P3` 开始时重新计算连通分量。
   - **单段与多跳路径线损（`Multiplicative Path Loss`）**：每条走廊 $\ell$ 容量 $\bar F_\ell$（单回 `60`、双回 `120`、超导 `240` 电/周期，每 `tick` 为 `1/10`），单段线损率 $\lambda_\ell = \min(35\%,\ 1.5\% \cdot D_\ell/10)$（`E07` 后 `0.9%`，`E09` 超导 `0.2%`，`E12` 跨洲封顶 `8%`）。当电力沿多跳路径 $\mathcal{P} = (\ell_1, \dots, \ell_m)$ 从送端 $u$ 输送至受端 $v$ 时，沿途存活率按**连乘**计算：
     $$\eta(\mathcal{P}) = \prod_{\ell \in \mathcal{P}} (1 - \lambda_\ell), \quad f_{\text{recv}}(v) = f_{\text{sent}}(u) \cdot \eta(\mathcal{P})$$
2. **三类储能参数表与无环套利基准**：

| 储能 | 前置 | 设施与装机 | 能量容量 | 充/放功率（电/周期） | 往返效率 $\eta_{\text{rt}}$ | 衰减与维护 |
|---|---|---|---:|---:|---:|---|
| 电化学储能站 | `E04` | `S2` 槽位 + `battery × 8` | 80 | 10 / 10 | 85% | 每等效满循环健康度 `-0.8%`，`< 80%` 补 `battery × 2` |
| 抽水蓄能 | `E02 + L01` | `S2` 槽位（山地+河流区）；建设 `steel 30 + cement 60 + basic_parts 6`，工期 `30` 周期 | 400 | 40 / 40 | 75% | 无循环衰减；来水 $Q_r < 1$ 时可用蓄能上限按 $Q_r$ 折减 |
| 氢储能 | `E06` | `P024` 制氢 + 储罐库存 + `P074` 发电 | 按 `hydrogen` 库存 | 由产线数决定 | 约 25% | 无 |

   - 充电效率与放电效率各取 $\sqrt{\eta_{\text{rt}}}$，荷电状态 `SOC` 以 `mU` 记账。
   - **`auto`模式先选方向，再单边报价**：每周期首tick的P1读取截至上一周期末的本地Hub实付均价 $p_{h,c-1}$ 与近10周期同一Hub价格中位数 $m_h$，均以RU/电计。历史不足10期时取已有周期；完全无历史则idle。若 $p_{h,c-1}<0.85m_h$，本周期只申报充电买价 $b_{\text{chg}}=0.85m_h$；若 $p_{h,c-1}>1.15m_h$，只申报放电卖价 $o_{\text{dis}}=\max(\text{avg_charge_cost}/\eta_{\text{rt}},1.15m_h)$；其余含等号为idle、不挂单。方向冻结至周期末；已有单边报价仍受本tick实际SOC、功率、预算和网络容量限制。不得同时挂充/放两边，也不因本周期故障或现价改变方向。

---

###### 4. 逐路径配电与按成交报价结算（Round 4，AR-016/017/045）

取消Round3沿“实际潮流DAG”递推节点价格的规则；多笔简单路径的并集可能有环，价格下限连乘会无解。当前规则采取**按实际成交切片及损耗收费**，不称LMP，不产生未经资金支持的阻塞租。代价是价格不再表达全网边际机会成本，后续需比较策略/效率。

1. P1按期初燃料、冷却、可用劳动计算本tick机组上下限；燃料/冷却预约守恒，调度结束只消耗实际物理发电部分，最低稳燃多余量作弃热不收费。报价MC=(燃料参考成本/额定输出)+OM，OM火核氢.2、风光水.05；最低稳燃切片为0报价，但真实燃料仍已购且会消耗。所有报价转期初汇率RU。无任何国库自动保本补贴，经营者可选择关机。
2. 买方P1预留可支付RU预算（需要换汇须已成交），用户电价cap补贴也须真实预留；无钱的需求先缩至可负担量，不能本拍免费用电、下拍才停。负荷预算约束含用户+已锁补贴；buy_limit为用户声明全额送达保留价。B0固定rank0；各国自定B1..B4置换映射rank1..4，跨国同rank一起处理；B5固定rank5。默认B0–B4限价50本币，B5申报0..50。
3. 按rank升序：先本地自供，按机组报价/H排序，受买价和预算约束；再处理可达的未满足负荷。当前满足率最小者优先，并列按H(seed,tick,rank,load_id)。源-汇在残余网络中选择送达成本最小**简单路径**，平局先边数再路径H；成本=源报价/路径存活率+各边每送端单位.01RU通行费折至受端。枚举语义唯一，实现可用非负广义最短路；同方向共享边容量，双向占同一总容量，不能两方向各得满额。
4. 最小分配量1mU受端电。对选定负荷/路径，按该（源，负荷，路径）的累计受端量从受端反向逐边ceil到mU得累计送端量，本次源/边用量为其与上次累计值之差，必须满足源/边容量与锁款；不可行则排除该路径再选，穷尽则本rank冻结该负荷。连续批量可以一次推进至下个满足率交点/容量/预算/需求边界，结果必须等价逐mU序列。排除不可达负荷后继续别的负荷；不把A10电、A/B需5、边cap1错误缩成各3，实际本地A5、B1。所有配额守恒，余量可给后rank，故不宣称全局max-min最优。
5. B5按保留买价降序先分档，同价使用上述满足率与路径规则。每笔成交的实际送达价格必须≤该B5限价，任意其他负荷开启不会追溯抬高已经成交电价。高优先级未满足但不可达的负荷不阻止孤立子区B5利用剩余电；同一可达源的余量必已先供高优先级。
6. 结算按路径receipt：用户+补贴真实借记=源实际注入量×该切片报价+沿路实际送端量×.01RU。发电方和线路方依这同一receipt分账；所有舍入按11，线路收入为非负通行费，不是节点价格差。单源100送90、源价1、无收费示例：受端90电共付100，单价100/90，源收100。A低价1与高价10分别供两类负荷，已成交低价电不改收10。
7. 本地统计电价为该Hub实际使用电量加权送达价；零用电沿用前价（初值2本币），另报欠供率。用户cap仅分摊付款来源，不降低发电应收；锁定补贴不足时在准入阶段缩量。CPI读取该统计价，不能用统计价重新结算。

auto储能方向与单边报价唯一按§3“先选方向，再单边报价”执行；例如历史中位10RU、上期Hub价10RU，本周期即使燃油边际价升到15RU也保持idle。手动charge/discharge/idle同拍互斥，不能给自己充放电或重复扣核泵SOC。

###### 5. 数据中心作为大型柔性负荷

- 数据中心仅对已分配任务的在线加速器按代际耗电（闲置算力耗电为 `0`，见 [04 四步算力-电力时序](04_technology_tree.md)），其中运营/推理/对齐部分归 `B4`，训练部分归 `B5`。
- 同一电网中数据中心总负荷超过该电网可调度容量 `25%` 时，引擎在观测中给出 `grid_stress` 警告。

##### AI 算力设施、数据与住宅区（v1.3）

AI 线的完整规则见 [04 AI 科技线](04_technology_tree.md)，本节只列工业目录接口：

| 代际 | 物品 | 制造配方 | 每台算力 | 每台满载耗电 | 数据中心配方（50 台/座） |
|---|---|---|---:|---:|---|
| G1 | `accelerator` | `P108`（`AI01`，电子厂 `S2`，`chip × 4`） | 1.0 | 2.0 | `P109`（`S3`）：额定算力 50，满载电 100 |
| G2 | `accelerator_g2` | `P115`（`AI02 + C04`，电子厂 `S3`，`advanced_chip × 4 + precision_parts × 1`） | 3.0 | 3.0 | `P118`（`S3`）：额定算力 150，满载电 150 |
| G3 | `accelerator_g3` | `P116`（`AI02 + C09`，电子厂 `S4/S5`，`photonic_chip × 2 + advanced_chip × 2`） | 8.0 | 3.0 | `P119`（`S5`）：额定算力 400，满载电 150 |

- 加速器作为数据中心装机（`installed`）一次性消耗，寿命 `400` 周期，每周期末按初始额定装机存量的 `1/400` 定额线性报废（每座数据中心每周期固定损耗 `0.125` 台 = `125 mU`，`400` 周期恰好线性耗尽至 `0` 台），需补装。一座数据中心只装一种代际。
- `compute`（算力）与 `curated_data`（精标数据）是流量：算力每周期在训练、各类推理部署、推理服务出售与对齐之间分配，不入库、不可交易；`P117` 产出的人工精标数据进入本国存量 $D_{\text{cur}}^{\text{human}}$（`C14` 合成数据增量进入 $D_{\text{syn}}$）。
- **住宅区** `P110`（`BASE`，`S1` 专用设施）：装机 `cement 20 + steel 5` 代替 `S1` 通用建设投入，常驻维护劳动 `0.5`，不耗电（居民用电已计入民生篮子 `B1`）；每座输出住房容量 `100`（流量 `housing_capacity`）。
- **新增发电配方**：`P111` 燃气、`P112` 水电、`P113` 风电、`P114` 光伏，参数见上节机组表。

##### 资源采掘、拆解与整机部署

12 种自然资源由位于资源分区的 `G1`（`BASE`）或 `G2`（深采升级）采掘/采集场产出：10 种 `finite_deposit` 矿藏在剩余储量比 `< 30%` 时按尾矿曲线平滑衰减至枯竭；`water` 受降水与上游 `L06` 截流约束（`A01` 水库平抑波动），`biomass` 按逻辑斯蒂方程再生。

废钢与废铜仅来自资产拆解，只返还资产建设配方直接消耗钢材/铜材的 `50%`，不递归返还中间件金属。整机制造完成后必须实际部署至车船队、作战编队或经 `S3/S5` 发射场消耗燃料入轨（satellite寿命与轨道槽见03），躺在仓库中的整机不自动产生运力、战力或视野。

##### 产线与装备选择

| 决策 | 可选择的方向 | 必须承担的代价 |
|---|---|---|
| 产线架构 | 通用、专用、自动化、柔性 | 人力、用电、设备、峰值产能与转产时间不同 |
| 芯片路线 | 成熟或先进 | 设备性能/密度与供应链复杂度不同；成熟路线继续可用 |
| 能源体系 | 燃料、电网、风光储能、核能、氢能 | 建设、燃料、天气、冷却、输送和转换损耗不同 |
| 食物体系 | 耕地、机械化、受控环境 | 土地、劳动力、化工、燃料、电力与天气暴露不同 |
| 供应链 | 自产、进口或多来源组合 | 建设时间、运输、履约和单点故障风险不同 |
| 装备设计 | 通用易修、精确制导、复合减重、无人化 | 双槽位改装件、重量油耗、操作人员、侦察精度依赖与维修材料不同 |

整机平台与双槽位配件的部署属性见 [03_warfare_diplomacy_intelligence.md](03_warfare_diplomacy_intelligence.md)，引用本目录物品ID，编制单元另见military.json。

<!-- BEGIN GENERATED INDUSTRY -->

##### 设施档位

| ID | 档位 | 配方等级上限 | 产线数 | 建设投入 | 工期/周期 | 每 20 周期维护 |
| --- | --- | --- | --- | --- | --- | --- |
| S1 | 基础设施 | 1 | 1 | 钢材 × 6；水泥 × 6；基础机件 × 2 | 8 | 基础机件 × 0.1 |
| S2 | 标准工厂 | 2 | 1 | 钢材 × 16；水泥 × 16；基础机件 × 8 | 20 | 基础机件 × 0.25 |
| S3 | 先进工厂 | 3 | 1 | 钢材 × 32；水泥 × 32；精密部件 × 8；自动化模块 × 4 | 40 | 精密部件 × 0.1 |
| S4 | 高密度综合设施 | 3 | 2 | 钢材 × 48；水泥 × 48；精密部件 × 16；先进芯片 × 8；自动化模块 × 8 | 80 | 精密部件 × 0.2；自动化模块 × 0.05 |
| S5 | 前沿综合设施 | 4 | 2 | 钢材 × 64；水泥 × 64；高温合金 × 8；智能核心 × 2；自动化模块 × 8 | 120 | 高温合金 × 0.1；智能核心 × 0.02 |

##### 制造产线模式

| ID | 模式 | 前置 | 容量 | 单位劳动系数 | 单位电力系数 | 转产/周期 | 额外装机 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| general | 通用人工线 | BASE | 1 | 1.4 | 0.8 | 2 | — |
| specialized | 专用标准线 | I03 + R04 | 1.35 | 0.8 | 1 | 8 | 精密部件 × 2 |
| automated | 自动化线 | I05 + C06 | 1.8 | 0.35 | 1.3 | 6 | 自动化模块 × 2；控制模块 × 1 |
| flexible | 柔性线 | I07 | 1.1 | 0.9 | 1.1 | 1 | 自动化模块 × 1；控制模块 × 2；精密部件 × 1 |
| additive | 增材线 | I10 | 0.9 | 0.5 | 1.6 | 0.5 | 自动化模块 × 1；计算设备 × 1 |

适用厂类：冶金厂、材料厂、化工厂、机械厂、电子厂、食品厂、轻工厂、制药厂、装备厂、船厂、航空厂。

##### 原料与回收物来源

| 物资 | 来源类型 | 约束 |
| --- | --- | --- |
| 铁矿 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 铜矿 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 铝土矿 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 煤 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 原油 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 天然气 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 石料 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 石英 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 稀有矿 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 铀矿 | finite_deposit | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 生物质 | renewable_limited | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 水 | renewable_limited | 采掘定额见 data/runtime_rules.json:extraction；只取本地储量/本期来水，G2参数与耗尽边界见02。 |
| 废钢 | salvage | 仅拆解资产产生；返还该资产建造配方直接消耗钢材的 50%，不递归返还中间品中的金属。 |
| 废铜 | salvage | 仅拆解资产产生；返还该资产建造配方直接消耗铜材的 50%，不递归返还中间品中的金属。 |

##### 物品与流量字典

| ID | 名称 | 类型 |
| --- | --- | --- |
| iron_ore | 铁矿 | 地点库存 |
| copper_ore | 铜矿 | 地点库存 |
| bauxite | 铝土矿 | 地点库存 |
| coal | 煤 | 地点库存 |
| crude_oil | 原油 | 地点库存 |
| natural_gas | 天然气 | 地点库存 |
| stone | 石料 | 地点库存 |
| quartz | 石英 | 地点库存 |
| rare_ore | 稀有矿 | 地点库存 |
| uranium_ore | 铀矿 | 地点库存 |
| biomass | 生物质 | 地点库存 |
| water | 水 | 地点库存 |
| scrap_steel | 废钢 | 地点库存 |
| scrap_copper | 废铜 | 地点库存 |
| grain | 粮食 | 地点库存 |
| steel | 钢材 | 地点库存 |
| copper | 铜材 | 地点库存 |
| aluminum | 铝材 | 地点库存 |
| glass | 玻璃 | 地点库存 |
| cement | 水泥 | 地点库存 |
| fuel | 燃油 | 地点库存 |
| chemicals | 基础化学品 | 地点库存 |
| pure_chemicals | 高纯化学品 | 地点库存 |
| alloy | 合金 | 地点库存 |
| composite | 复合材料 | 地点库存 |
| basic_parts | 基础机件 | 地点库存 |
| precision_parts | 精密部件 | 地点库存 |
| electronic_parts | 电子元件 | 地点库存 |
| chip | 成熟芯片 | 地点库存 |
| advanced_chip | 先进芯片 | 地点库存 |
| clean_substrate | 超净基材 | 地点库存 |
| battery | 电池 | 地点库存 |
| hydrogen | 氢载能体 | 地点库存 |
| nuclear_fuel | 核燃料组件 | 地点库存 |
| fertilizer | 肥料 | 地点库存 |
| medicine | 药品 | 地点库存 |
| medical_supplies | 精密医疗用品 | 地点库存 |
| structure_module | 预制结构模块 | 地点库存 |
| automation_module | 自动化模块 | 地点库存 |
| control_module | 控制模块 | 地点库存 |
| sensor | 传感器 | 地点库存 |
| communication_equipment | 通信设备 | 地点库存 |
| computing_equipment | 计算设备 | 地点库存 |
| food | 食品 | 地点库存 |
| consumer_goods | 民用品 | 地点库存 |
| renewable_equipment | 风光设备 | 地点库存 |
| reactor_module | 反应堆模块 | 地点库存 |
| lab_supplies | 实验耗材 | 地点库存 |
| engineering_pack | 标准试验包 | 地点库存 |
| precision_pack | 精密试验包 | 地点库存 |
| system_pack | 系统试验包 | 地点库存 |
| vehicle | 运输车辆 | 地点库存 |
| locomotive | 机车 | 地点库存 |
| hull | 船体 | 地点库存 |
| light_structure | 轻量结构件 | 地点库存 |
| airframe | 航空机体 | 地点库存 |
| ship_engine | 舰船动力组件 | 地点库存 |
| armored_chassis | 装甲底盘 | 地点库存 |
| firepower_module | 火力组件 | 地点库存 |
| ammunition | 通用弹药 | 地点库存 |
| guidance_module | 制导模块 | 地点库存 |
| precision_ammunition | 精确弹药 | 地点库存 |
| radar_module | 雷达模块 | 地点库存 |
| autonomy_module | 自主控制组件 | 地点库存 |
| orbital_module | 轨道组件 | 地点库存 |
| drone_airframe | 无人机机体 | 地点库存 |
| freighter | 货船整机 | 地点库存 |
| transport_aircraft | 运输机整机 | 地点库存 |
| armored_unit | 装甲平台整机 | 地点库存 |
| artillery_unit | 支援火力整机 | 地点库存 |
| escort_vessel | 护航舰整机 | 地点库存 |
| submarine | 潜航平台整机 | 地点库存 |
| aerial_unit | 有人航空整机 | 地点库存 |
| ground_drone | 无人地面整机 | 地点库存 |
| air_drone | 无人航空整机 | 地点库存 |
| satellite | 轨道节点整机 | 地点库存 |
| electricity | 电力 | 网络/项目流量 |
| research_points | 定向研究点 | 网络/项目流量 |
| advanced_computing_equipment | 高密度计算设备 | 地点库存 |
| frontier_pack | 前沿试验包 | 地点库存 |
| breakthrough_pack | 突破验证包 | 地点库存 |
| superalloy | 高温合金 | 地点库存 |
| metamaterial | 超构材料 | 地点库存 |
| superconductor | 超导线材 | 地点库存 |
| fusion_fuel | 聚变燃料 | 地点库存 |
| fusion_module | 聚变堆模块 | 地点库存 |
| photonic_chip | 光子芯片 | 地点库存 |
| ai_core | 智能核心 | 地点库存 |
| quantum_module | 量子计算模块 | 地点库存 |
| gene_therapy | 基因治疗包 | 地点库存 |
| maglev_module | 磁浮轨道模块 | 地点库存 |
| ew_module | 电子战模块 | 地点库存 |
| swarm_unit | 集群作战单元 | 地点库存 |
| energy_weapon | 定向能武器 | 地点库存 |
| reusable_launcher | 可复用运载器 | 地点库存 |
| hypersonic_airframe | 高超声速机体 | 地点库存 |
| hypersonic_missile | 高超声速弹 | 地点库存 |
| orbital_platform | 轨道工业平台 | 地点库存 |
| crypto_module | 加密模块 | 地点库存 |
| cyber_suite | 网络作战套件 | 地点库存 |
| remediation_agent | 土壤修复剂 | 地点库存 |
| carbon_capture_unit | 碳捕集机组 | 地点库存 |
| accelerator | AI 加速器 | 地点库存 |
| compute | 算力 | 网络/项目流量 |
| housing_capacity | 住房容量 | 网络/项目流量 |
| accelerator_g2 | 先进 AI 加速器（G2） | 地点库存 |
| accelerator_g3 | 光子 AI 加速器（G3） | 地点库存 |
| curated_data | 精标数据 | 网络/项目流量 |

##### 全部配方

电/人列为基准耗电与当期劳动占用；装机列只在安装时消耗。所有数量均为抽象游戏单位。

| ID / 名称 | 厂类 / 等级 | 科技前置 | 每周期投入 | 每周期产出 | 电 / 人 | 一次性装机 |
| --- | --- | --- | --- | --- | --- | --- |
| P001 基础冶钢 | 冶金厂 / 1 | BASE | 铁矿 × 4；煤 × 2；水 × 1 | 钢材 × 3 | 2 / 4 | — |
| P002 铜材冶炼 | 冶金厂 / 1 | BASE | 铜矿 × 3；煤 × 1 | 铜材 × 2 | 3 / 3 | — |
| P003 铝材冶炼 | 冶金厂 / 2 | I01 | 铝土矿 × 4；基础化学品 × 1 | 铝材 × 2 | 8 / 3 | — |
| P004 玻璃制造 | 材料厂 / 1 | BASE | 石英 × 3；煤 × 1 | 玻璃 × 2 | 2 / 3 | — |
| P005 水泥制造 | 材料厂 / 1 | BASE | 石料 × 3；煤 × 1 | 水泥 × 3 | 2 / 3 | — |
| P006 原油炼制 | 化工厂 / 1 | BASE | 原油 × 4 | 燃油 × 3；基础化学品 × 1 | 2 / 3 | — |
| P007 基础煤化工 | 化工厂 / 1 | BASE | 煤 × 2；水 × 2 | 基础化学品 × 2 | 3 / 3 | — |
| P008 高纯化工 | 化工厂 / 2 | I02 | 基础化学品 × 2；水 × 2 | 高纯化学品 × 2 | 4 / 4 | — |
| P009 合金制造 | 冶金厂 / 2 | I01 | 钢材 × 2；铝材 × 1；稀有矿 × 1 | 合金 × 3 | 5 / 4 | — |
| P010 复合材料 | 材料厂 / 2 | I04 | 基础化学品 × 2；玻璃 × 1；铝材 × 1 | 复合材料 × 2 | 4 / 4 | — |
| P011 基础机件 | 机械厂 / 1 | BASE | 钢材 × 2；铜材 × 1 | 基础机件 × 1 | 2 / 3 | — |
| P012 电子元件 | 电子厂 / 1 | BASE | 铜材 × 1；玻璃 × 1；基础化学品 × 1 | 电子元件 × 2 | 3 / 3 | — |
| P013 精密部件 | 机械厂 / 2 | I03 | 基础机件 × 2；电子元件 × 1；合金 × 1 | 精密部件 × 2 | 5 / 5 | — |
| P014 超净基材 | 材料厂 / 3 | I06 | 高纯化学品 × 2；石英 × 2 | 超净基材 × 2 | 8 / 5 | — |
| P015 成熟芯片 | 电子厂 / 2 | C03 | 玻璃 × 1；高纯化学品 × 1；电子元件 × 1 | 成熟芯片 × 2 | 6 / 5 | — |
| P016 先进芯片 | 电子厂 / 3 | C04 | 成熟芯片 × 2；超净基材 × 2；稀有矿 × 1 | 先进芯片 × 2 | 12 / 6 | — |
| P017 传感器 | 电子厂 / 1 | C01 | 电子元件 × 2；玻璃 × 1 | 传感器 × 1 | 2 / 3 | — |
| P018 通信设备 | 电子厂 / 1 | C02 | 电子元件 × 2；铜材 × 1 | 通信设备 × 1 | 2 / 3 | — |
| P019 成熟计算设备 | 电子厂 / 2 | C05 | 成熟芯片 × 2；精密部件 × 1；通信设备 × 1 | 计算设备 × 1 | 4 / 5 | — |
| P020 工业控制模块 | 电子厂 / 2 | C06 | 电子元件 × 2；成熟芯片 × 1；通信设备 × 1 | 控制模块 × 1 | 4 / 4 | — |
| P021 自动化模块 | 机械厂 / 2 | I05 + C06 | 精密部件 × 2；控制模块 × 1 | 自动化模块 × 1 | 6 / 5 | — |
| P022 风光设备 | 机械厂 / 2 | E03 | 钢材 × 2；玻璃 × 2；电子元件 × 1 | 风光设备 × 1 | 4 / 4 | — |
| P023 储能电池 | 化工厂 / 2 | E04 | 铜材 × 1；高纯化学品 × 1；稀有矿 × 1 | 电池 × 2 | 4 / 4 | — |
| P024 电解制氢 | 化工厂 / 2 | E06 | 水 × 4 | 氢载能体 × 3 | 12 / 3 | — |
| P025 核燃料组件 | 化工厂 / 2 | E05 | 铀矿 × 2；高纯化学品 × 2；合金 × 1 | 核燃料组件 × 1 | 6 / 5 | — |
| P026 反应堆模块 | 机械厂 / 3 | E05 | 合金 × 6；精密部件 × 4；控制模块 × 2 | 反应堆模块 × 1 | 10 / 8 | — |
| P027 合成肥料 | 化工厂 / 1 | A02 | 基础化学品 × 2；天然气 × 1 | 肥料 × 3 | 2 / 3 | — |
| P028 基础农业 | 农场 / 1 | BASE | 水 × 2 | 粮食 × 4 | 0 / 6 | — |
| P029 机械化农业 | 农场 / 2 | A02 + A03 | 水 × 2；肥料 × 1；燃油 × 0.5 | 粮食 × 7 | 1 / 3 | 运输车辆 × 1 |
| P030 受控环境农业 | 受控农场 / 2 | A05 | 水 × 2；肥料 × 1 | 粮食 × 5 | 6 / 3 | 控制模块 × 1 |
| P031 食品加工 | 食品厂 / 1 | BASE | 粮食 × 3；水 × 1 | 食品 × 3 | 1 / 3 | — |
| P032 民用品制造 | 轻工厂 / 1 | BASE | 钢材 × 1；生物质 × 1；基础化学品 × 1 | 民用品 × 3 | 2 / 3 | — |
| P033 基础药品 | 制药厂 / 2 | A04 | 基础化学品 × 2；生物质 × 1；玻璃 × 1 | 药品 × 2 | 4 / 5 | — |
| P034 生物化工 | 化工厂 / 2 | A06 | 粮食 × 3；水 × 2 | 基础化学品 × 2 | 4 / 5 | — |
| P035 精密医疗用品 | 制药厂 / 3 | A08 | 药品 × 2；高纯化学品 × 1；先进芯片 × 1 | 精密医疗用品 × 2 | 6 / 6 | — |
| P036 运输车辆 | 装备厂 / 2 | L02 | 基础机件 × 2；钢材 × 3；燃油 × 1 | 运输车辆 × 1 | 3 / 5 | — |
| P037 机车 | 装备厂 / 2 | L03 | 钢材 × 5；基础机件 × 3；燃油 × 1 | 机车 × 1 | 5 / 6 | — |
| P038 船体 | 船厂 / 2 | N01 | 钢材 × 5；基础机件 × 2 | 船体 × 1 | 5 / 6 | — |
| P039 轻量结构件 | 材料厂 / 2 | N02 | 铝材 × 2；合金 × 1 | 轻量结构件 × 2 | 4 / 4 | — |
| P040 航空机体 | 航空厂 / 2 | N03 | 轻量结构件 × 3；精密部件 × 2；电子元件 × 1 | 航空机体 × 1 | 6 / 6 | — |
| P041 舰船动力 | 机械厂 / 2 | N04 | 基础机件 × 2；合金 × 2；燃油 × 1 | 舰船动力组件 × 1 | 4 / 5 | — |
| P042 装甲底盘 | 装备厂 / 2 | G03 | 合金 × 3；基础机件 × 2 | 装甲底盘 × 1 | 5 / 6 | — |
| P043 火力组件 | 装备厂 / 2 | G04 | 钢材 × 2；精密部件 × 1；电子元件 × 1；基础化学品 × 1 | 火力组件 × 1 | 4 / 5 | — |
| P044 通用弹药 | 装备厂 / 1 | BASE | 钢材 × 1；基础化学品 × 1 | 通用弹药 × 4 | 3 / 3 | — |
| P045 制导模块 | 电子厂 / 2 | G06 | 传感器 × 1；成熟芯片 × 1；精密部件 × 1 | 制导模块 × 2 | 4 / 5 | — |
| P046 精确弹药 | 装备厂 / 2 | G06 | 通用弹药 × 2；制导模块 × 1 | 精确弹药 × 2 | 3 / 4 | — |
| P047 雷达模块 | 电子厂 / 2 | G05 | 通信设备 × 1；传感器 × 2；成熟芯片 × 1 | 雷达模块 × 1 | 5 / 5 | — |
| P048 自主控制组件 | 电子厂 / 3 | C07 | 自动化模块 × 1；计算设备 × 1；传感器 × 1 | 自主控制组件 × 1 | 6 / 6 | — |
| P049 轨道组件 | 航空厂 / 3 | N06 | 合金 × 2；轻量结构件 × 2；通信设备 × 1；成熟芯片 × 1；精密部件 × 1 | 轨道组件 × 1 | 10 / 7 | — |
| P050 无人机机体 | 航空厂 / 3 | N07 | 复合材料 × 2；精密部件 × 1；自动化模块 × 1 | 无人机机体 × 1 | 6 / 6 | — |
| P051 预制结构模块 | 材料厂 / 2 | L08 | 钢材 × 2；水泥 × 3；基础机件 × 1 | 预制结构模块 × 2 | 3 / 4 | — |
| P052 货船装配 | 船厂 / 2 | L04 + N04 | 船体 × 2；舰船动力组件 × 1；通信设备 × 1 | 货船整机 × 1 | 5 / 6 | — |
| P053 运输机装配 | 航空厂 / 2 | L05 | 航空机体 × 1；基础机件 × 2；通信设备 × 1 | 运输机整机 × 1 | 6 / 6 | — |
| P054 装甲平台装配 | 装备厂 / 2 | G03 | 装甲底盘 × 1；火力组件 × 1；通信设备 × 1 | 装甲平台整机 × 1 | 4 / 6 | — |
| P055 支援火力装配 | 装备厂 / 2 | G04 | 运输车辆 × 1；火力组件 × 2；通信设备 × 1 | 支援火力整机 × 1 | 4 / 5 | — |
| P056 护航舰装配 | 船厂 / 2 | N04 + G04 | 船体 × 2；舰船动力组件 × 1；火力组件 × 2；通信设备 × 1 | 护航舰整机 × 1 | 6 / 7 | — |
| P057 潜航平台装配 | 船厂 / 3 | N05 | 船体 × 2；舰船动力组件 × 1；电池 × 4；传感器 × 2 | 潜航平台整机 × 1 | 8 / 8 | — |
| P058 有人航空平台装配 | 航空厂 / 2 | N03 + G04 | 航空机体 × 1；火力组件 × 1；传感器 × 1；通信设备 × 1 | 有人航空整机 × 1 | 6 / 6 | — |
| P059 无人地面平台装配 | 装备厂 / 3 | G08 | 装甲底盘 × 1；自主控制组件 × 1；电池 × 2 | 无人地面整机 × 1 | 5 / 5 | — |
| P060 无人航空平台装配 | 航空厂 / 3 | N07 | 无人机机体 × 1；自主控制组件 × 1；电池 × 2 | 无人航空整机 × 1 | 5 / 5 | — |
| P061 轨道节点装配 | 航空厂 / 3 | N06 | 轨道组件 × 2；传感器 × 1；通信设备 × 1 | 轨道节点整机 × 1 | 8 / 7 | — |
| P062 实验耗材 | 材料厂 / 1 | BASE | 玻璃 × 1；基础化学品 × 1 | 实验耗材 × 4 | 2 / 2 | — |
| P063 标准试验包 | 机械厂 / 1 | BASE | 钢材 × 1；基础机件 × 1；玻璃 × 1 | 标准试验包 × 2 | 2 / 3 | — |
| P064 精密试验包 | 机械厂 / 2 | I03 | 精密部件 × 1；传感器 × 1；高纯化学品 × 1 | 精密试验包 × 2 | 4 / 4 | — |
| P065 系统试验包 | 电子厂 / 2 | C03 | 精密部件 × 1；成熟芯片 × 1；通信设备 × 1；电池 × 1 | 系统试验包 × 2 | 6 / 5 | — |
| P066 基础废钢回收 | 冶金厂 / 1 | BASE | 废钢 × 4；煤 × 1 | 钢材 × 2 | 3 / 3 | — |
| P067 基础废铜回收 | 冶金厂 / 1 | BASE | 废铜 × 4；煤 × 1 | 铜材 × 2 | 3 / 3 | — |
| P068 高效废钢回收 | 冶金厂 / 2 | I08 | 废钢 × 4 | 钢材 × 3 | 4 / 4 | — |
| P069 高效废铜回收 | 冶金厂 / 2 | I08 | 废铜 × 4 | 铜材 × 3 | 4 / 4 | — |
| P070 基础燃煤发电 | 电站 / 1 | BASE | 煤 × 2；水 × 2 | 电力 × 10 | 0 / 3 | 基础机件 × 1 |
| P071 燃油发电 | 电站 / 1 | E01 | 燃油 × 2；水 × 1 | 电力 × 12 | 0 / 3 | 基础机件 × 1 |
| P072 风光发电 | 电站 / 2 | E03 | — | 电力 × 9 | 0 / 1 | 风光设备 × 2 |
| P073 核能发电 | 电站 / 3 | E05 | 核燃料组件 × 0.05；水 × 2 | 电力 × 20 | 0 / 5 | 反应堆模块 × 1 |
| P074 氢能发电 | 电站 / 2 | E06 | 氢载能体 × 1 | 电力 × 3 | 0 / 2 | 基础机件 × 2 |
| P075 基础实验室 | 实验室 / 1 | BASE | 实验耗材 × 1 | 定向研究点 × 1 | 1 / 3 | — |
| P076 工程实验室 | 实验室 / 2 | R03 | 实验耗材 × 1；精密试验包 × 0.1 | 定向研究点 × 3 | 3 / 5 | 精密部件 × 2 |
| P077 计算实验室 | 实验室 / 3 | R07 | 实验耗材 × 1；系统试验包 × 0.1 | 定向研究点 × 12 | 8 / 6 | 计算设备 × 2 |
| P078 高密度计算设备 | 电子厂 / 3 | C04 + C05 | 先进芯片 × 2；精密部件 × 1；通信设备 × 1 | 高密度计算设备 × 1 | 6 / 6 | — |
| P079 高密度计算实验室 | 实验室 / 3 | R07 + C04 | 实验耗材 × 1；系统试验包 × 0.1 | 定向研究点 × 18 | 10 / 6 | 高密度计算设备 × 2 |
| P080 高温合金 | 冶金厂 / 3 | I09 | 合金 × 3；稀有矿 × 2；高纯化学品 × 1 | 高温合金 × 2 | 10 / 6 | — |
| P081 超构材料 | 材料厂 / 4 | I11 | 复合材料 × 2；超净基材 × 1；高温合金 × 1；稀有矿 × 1 | 超构材料 × 1 | 14 / 6 | — |
| P082 超导线材 | 冶金厂 / 3 | E09 | 铜材 × 2；稀有矿 × 1；高纯化学品 × 1 | 超导线材 × 2 | 12 / 5 | — |
| P083 快堆发电 | 电站 / 3 | E10 | 核燃料组件 × 0.02；水 × 0.5 | 电力 × 30 | 0 / 5 | 反应堆模块 × 1；高温合金 × 2 |
| P084 聚变燃料 | 化工厂 / 4 | E11 | 氢载能体 × 2；稀有矿 × 1 | 聚变燃料 × 1 | 10 / 4 | — |
| P085 聚变堆模块 | 机械厂 / 4 | E11 | 超导线材 × 6；高温合金 × 4；控制模块 × 2；高密度计算设备 × 1 | 聚变堆模块 × 1 | 16 / 10 | — |
| P086 聚变发电 | 电站 / 4 | E11 | 聚变燃料 × 0.1；水 × 1 | 电力 × 80 | 0 / 6 | 聚变堆模块 × 1 |
| P087 光子芯片 | 电子厂 / 4 | C09 | 超净基材 × 2；稀有矿 × 1；玻璃 × 1 | 光子芯片 × 1 | 14 / 6 | — |
| P088 智能核心 | 电子厂 / 3 | C10 | 高密度计算设备 × 1；自主控制组件 × 1 | 智能核心 × 1 | 10 / 6 | — |
| P089 量子计算模块 | 电子厂 / 4 | C11 | 光子芯片 × 2；超导线材 × 2；超净基材 × 1 | 量子计算模块 × 1 | 18 / 7 | — |
| P090 合成食品 | 食品厂 / 3 | A09 | 基础化学品 × 1；水 × 2；生物质 × 1 | 食品 × 5 | 8 / 3 | — |
| P091 基因治疗包 | 制药厂 / 4 | A11 | 精密医疗用品 × 2；高纯化学品 × 2 | 基因治疗包 × 1 | 10 / 7 | 智能核心 × 1 |
| P092 磁浮轨道模块 | 材料厂 / 3 | L09 | 超导线材 × 2；预制结构模块 × 2；控制模块 × 1 | 磁浮轨道模块 × 1 | 8 / 5 | — |
| P093 电子战模块 | 电子厂 / 3 | G09 | 雷达模块 × 1；计算设备 × 1；传感器 × 1 | 电子战模块 × 1 | 8 / 5 | — |
| P094 集群作战单元 | 装备厂 / 3 | G10 | 无人地面整机 × 2；无人航空整机 × 2；智能核心 × 1 | 集群作战单元 × 1 | 10 / 6 | — |
| P095 定向能武器 | 装备厂 / 4 | G11 | 超导线材 × 2；电池 × 4；精密部件 × 2；控制模块 × 1 | 定向能武器 × 1 | 12 / 6 | — |
| P096 可复用运载器 | 航空厂 / 4 | N09 | 高温合金 × 3；轻量结构件 × 4；控制模块 × 2；燃油 × 4 | 可复用运载器 × 1 | 14 / 8 | — |
| P097 高超声速机体 | 航空厂 / 4 | N10 | 高温合金 × 2；复合材料 × 2；制导模块 × 1 | 高超声速机体 × 1 | 12 / 7 | — |
| P098 高超声速弹 | 装备厂 / 3 | N10 | 高超声速机体 × 1；制导模块 × 1；燃油 × 2 | 高超声速弹 × 2 | 8 / 5 | — |
| P099 轨道工业平台 | 航空厂 / 4 | N11 | 轨道组件 × 4；反应堆模块 × 1；智能核心 × 1 | 轨道工业平台 × 1 | 18 / 9 | — |
| P100 前沿试验包 | 电子厂 / 3 | R07 | 精密试验包 × 1；系统试验包 × 1；高密度计算设备 × 0.2 | 前沿试验包 × 1 | 10 / 6 | — |
| P101 突破验证包 | 电子厂 / 3 | R09 | 前沿试验包 × 2；高温合金 × 1；智能核心 × 0.5 | 突破验证包 × 1 | 14 / 7 | — |
| P102 自主实验室 | 实验室 / 4 | R11 | 实验耗材 × 1；突破验证包 × 0.05 | 定向研究点 × 45 | 20 / 4 | 智能核心 × 2；量子计算模块 × 1 |
| P103 加密模块 | 电子厂 / 1 | S01 | 电子元件 × 2；铜材 × 1 | 加密模块 × 1 | 2 / 3 | — |
| P104 网络作战套件 | 电子厂 / 3 | S03 | 计算设备 × 1；加密模块 × 2 | 网络作战套件 × 1 | 6 / 6 | — |
| P105 土壤修复剂 | 化工厂 / 2 | V02 | 基础化学品 × 2；生物质 × 1 | 土壤修复剂 × 2 | 3 / 4 | — |
| P106 海水淡化 | 水厂 / 2 | V03 | — | 水 × 6 | 6 / 2 | 基础机件 × 2 |
| P107 碳捕集机组 | 机械厂 / 3 | V05 | 钢材 × 2；高纯化学品 × 1；控制模块 × 1 | 碳捕集机组 × 1 | 6 / 5 | — |
| P108 AI 加速器（G1） | 电子厂 / 2 | AI01 | 成熟芯片 × 4 | AI 加速器 × 1 | 4 / 3 | — |
| P109 数据中心（G1） | 数据中心 / 3 | AI01 | — | 算力 × 50 | 100 / 2 | AI 加速器 × 50 |
| P110 住宅区 | 住宅区 / 1 | BASE | — | 住房容量 × 100 | 0 / 0.5 | 水泥 × 20；钢材 × 5 |
| P111 燃气发电 | 电站 / 1 | E01 | 天然气 × 2；水 × 1 | 电力 × 14 | 0 / 2 | 基础机件 × 1 |
| P112 水电站 | 电站 / 2 | E02 + L01 | — | 电力 × 15 | 0 / 2 | 基础机件 × 4；钢材 × 10；水泥 × 20 |
| P113 风电场 | 电站 / 2 | E03 | — | 电力 × 8 | 0 / 1 | 风光设备 × 2 |
| P114 光伏电站 | 电站 / 2 | E03 | — | 电力 × 7 | 0 / 1 | 风光设备 × 1 |
| P115 先进 AI 加速器（G2） | 电子厂 / 3 | AI02 + C04 | 先进芯片 × 4；精密部件 × 1 | 先进 AI 加速器（G2） × 1 | 8 / 4 | — |
| P116 光子 AI 加速器（G3） | 电子厂 / 4 | AI02 + C09 | 光子芯片 × 2；先进芯片 × 2 | 光子 AI 加速器（G3） × 1 | 10 / 4 | — |
| P117 数据工程 | 实验室 / 2 | AI01 | — | 精标数据 × 5 | 2 / 4 | 计算设备 × 1 |
| P118 数据中心（G2） | 数据中心 / 3 | AI02 + C04 | — | 算力 × 150 | 150 / 2 | 先进 AI 加速器（G2） × 50 |
| P119 数据中心（G3） | 数据中心 / 4 | AI02 + C09 | — | 算力 × 400 | 150 / 2 | 光子 AI 加速器（G3） × 50 |

##### 配方特别条件

- P028：需要耕地；产出乘以地力与天气系数

- P029：需要耕地；机械化不消除天气影响

- P030：不要求耕地；仍占建设用地与取水能力

- P072：实际输出乘以风光条件系数；不保证稳定出力

- P073：爬坡 5%/tick、最低稳燃 70%；冷却不足按实得水率降载，热应力满阈值 SCRAM 停堆 10 周期（见 05 电力系统）；每 200 周期换料停 10 周期

- P074：制氢再发电的总输出小于制氢耗电

- P078：与成熟计算设备为不同库存项；不能免除设备部署和维护。

- P079：先进设备路线的替代配方；不是所有四阶研究的强制前置。

- P083：冷却水降至热堆的 25%；乏燃料再处理计入国际核查透明度

- P086：冷启动需外部供电 400；等离子体失稳后停堆 10 周期

- P089：仅部署运行中的量子模块需供冷.2电/周期/模块；断冷一tick损当前健康10%，不损坏未部署仓库库存，损失book一次扣除。

- P090：不需耕地；food携带synthetic_food_share。theta<=0.30不折；theta>0.30时s_food_qual=min(s_food_raw,1-0.30*(theta-0.30)/0.70)，全合成份额封顶0.70；出生/饥荒使用物理满足率，见02/07。

- P099：成品在地面，须经 reusable_launcher 发射入轨方可运行

- P102：研究点不受 N^α 递减；任一常驻模块缺失即停机

- P106：必须临海；浓盐水排放使所在海域分区渔获与 biomass 再生 −10%

- P109：每座只装一种代际，G1 最多 50 台：算力 = 每台 1.0 × 在线台数 × 供电满足率；每台耗电 2/周期（推理归 B4、训练归 B5 可中断负荷）；训练与推理共用本国算力池，算力不入库、不可交易；加速器寿命 400 周期

- P110：住房容量仅供所在枢纽常住平民使用；建造装机替代S1外壳；每20周期维护cement 0.2，常驻劳动0.5。

- P111：爬坡 50%/tick，最低稳燃 20%，冷启动 1 tick；燃料按实际出力比例消耗

- P112：水电取流域实际出流/基准出流，干涸可为0；额定总量超过流域潜力时同比摊薄。A01只搬移显式水库蓄水，不造水。

- P113：出力 × 分区风况 W_r(t)（种子化 AR(1)，每 tick 更新）

- P114：出力 × 日照 S_r(t) = 昼夜曲线 × (1 − 0.7 云量) × 纬度系数；每周期 tick 0、8、9 无日照

- P117：每周期从本国原始数据存量 D_raw 扣 5 转为精标数据 D_cur；D_raw 不足按比例减产；D_raw 每周期增加 0.02×人口 + 0.1×装 sensor/control_module 的产线数

- P118：G2 每台算力 3.0、耗电 3/周期；其余同 P109

- P119：G3 每台算力 8.0、耗电 3/周期；须建于 S5 前沿综合设施；其余同 P109

<!-- END GENERATED INDUSTRY -->

##### 初始化配平与下游消耗闭环

1. **主要国家启动包**：27座S1、9座G1、全部人口与生产集中在Hub0的模板见01及runtime_rules；全国静态预算已复算，15周期动态自举仍待正式引擎验收，不能称全品类永久净正余量。
2. **目录终端物品消耗闭环**：v1.3 新增的 `accelerator / accelerator_g2 / accelerator_g3` 作为数据中心装机消耗并按 `1/400` 寿命线性报废；流量 `compute`、`curated_data`、`housing_capacity` 分别由 AI 训练/部署、训练数据存量与人口住房系数消耗。本表未作为其他制造配方原料的终端产出均已在民生消费篮子、模块化施工、多模态走廊车船队、作战编制双槽位改装及近地轨道发射规则中建立严格的物理消耗出口。

##### 系统耦合（0013，规范）

来源：用户 2026-11-03 11:35「我希望所有机制相互耦合，做到一体性」。完整矩阵、回路与有界性见 [10_system_coupling.md](10_system_coupling.md)（机器可读事实源 [`data/coupling.json`](data/coupling.json)）。工业与电力侧耦合规范：

- **C01 电费进入经营利润**：用电成本和发电收入以实际receipt现金为准，不以Hub统计均价重算；实物VA只作07目录值计分。电力仍不进入 $w^{\text{cat}}$，计分口径不变。
- **C06 进口平价**：见上文调度第 1 步；同样作用于原料与芯片的本币参考价。
- **C15 AI 电网调度**（需 `AI06`）：线损与强迫停运率各最多 `-30%`，见 [04 AI 科技线](04_technology_tree.md)。
- **C21 污染**：唯一式见02及runtime_rules.environment：基础.98留存、按实投V02再减.02*s、所有10类排放源CCS减80%。P093是电子战，不是治理；不另扣8污染。原型环保计量不作本规范实现证据。
- **C11 住宅区维护**：`P110` 每 `20` 周期耗 `cement × 0.2`，欠缴按 $D_{\text{maint}}$ 规则降可用率，有效容量 = $100\,\alpha_{\text{avail}}$。
- **C03/C04/C05 切负荷后果扩展**：公司设施近 `5` 周期 `B2–B4` 欠供率 $\bar\sigma_k$ 使 NPC 公允价乘以 $\max(0.7, 1 - 0.5\bar\sigma_k)$；黑网周期支持度额外 `-20 mU`；`B1` 欠供率 $\bar\delta_{\text{B1}}$ 使医疗系数 $M_{\text{eff}} = M(1 - 0.5\bar\delta_{\text{B1}})$；严重黑网（黑网 tick $\ge 30\%$ 且覆盖 $\ge 30\%$ 人口）触发金融危机。
- **C25 战区停运**：战区机组强迫停运率乘以 $(1 + 2(1 - Q_{\text{sec},r}))$，上限 `×3`（军政层）。
- **C28 信用约束跨境电力**：跨国线路可用容量乘以 $\min(1, \min(\text{Credit}_a, \text{Credit}_b)/0.6)$（军政层）。
- **C30 增发专款**：上市公司总股本固定为 `1,000,000` 股；二级增发仅能从国库所持国有股（`>= 51%` 底线之上）向市场释出，募资全额锁入公司建设专户 `CapexEscrow[p, k]`，仅可用于本行业新设施建材采购与建设。

##### Round 4 天气及电站调度边界

季节来水基数`season(c)=.8+.2*sin(2*pi*c/240)`；每流域rain按AR(1)：clip(1+.8*(rain_prev-1)+.1*Z,0,1.5)，初值1。本地自然来水=W0*season*rain，取水/水库后Q按02计算。风/云各自独立流，不共用同一个Z；全局排放仅扩大下一周期扰动标准差。地图的W0/风云均值/纬度/下游分叉权重在初始化清单冻结。

零耗燃料/水的风光水机组相关满足率取1；天气/水力可用率先乘入上限。STARTING预热时除聚变外每tick耗额定燃料/水的10%（额定周期量/100），外供电为0；有缺料本tick不推进，连续断供10tick回OFF，已耗料不退。人工预热人力按满员预约。ON的满发需求按本拍预计上限预留，若燃料或水不足同时裁上限，核冷另按专门状态机。冷却核泵上一tick欠供导致本tickSCRAM；不允许下一tick补电改写已经发生的历史。


##### Round 6 设施/线路耐久与修复（OR-005）

所有设施外壳、独立产线、走廊与仓库维护健康`health_mU∈[0,1000]`（新建1000）。保养系数alpha_maint与战损健康分开：产线实际可用率=`alpha_maint*shell_health*line_health`（后两者除1000）；发电上限、生产批量、住房/仓容按同样有效健康缩放；走廊容量=`base_capacity*health`，再乘C28和03封锁系数，不能把同一健康乘两次。任一必需外壳/产线健康0则停产，走廊0则断边；>0按比例工作，不另设隐藏阈值。

P4损毁在本tick P6即生效；本tick P3已经生成/消耗的电与燃料不回滚，下tick P3使用新健康。N10对S1–S3设施命中的一条产线健康置0，其他外壳/线路受单发25%最大健康伤害（扩充target_id域含可见走廊）；附伤按每个目标剩余健康×delta同时扣。外壳伤害削减外壳book、线伤削减该线装机book，只有被损坏部分扣一次；外壳归0同时使仍存各线book损毁，去重event_id。book与健康不相互无限递归。

修复由`industry/repair_asset`申请（设施/线/仓/边）：指定asset_id与目标健康target_health_mU（当前<目标≤1000）。记d=(目标-当前)/1000，**固定原始**结构或装机物料向量B0；总修复材料=d*B0（逐物品mU向上取整、整机装机件须整台）。总人工=2*d劳动周期，工期=max(1,ceil(20*d))周期，B3用电=2*d总电；资料均在受损资产修复账本中，不因转所有者重置B0。每tick按工期均匀扣预锁材料/工时/电，缺任一则暂停不白恢复；完成比例线性恢复健康。目标资产修复期间暂停生产/通行（修复计划可以取消，未用料退回原专户/物权）。

设施修复在本地Hub；边修复在命令指定的一个有权限端点组织材料/工人，不跨边瞬移。没有工厂也可修基础路，但必须有人力/材料/电；健康0的记录保留可修，主动demolish才删除记录/放建设槽。修复期间再次战损立即取消剩余修复、退未用料，已恢复部分按新伤受损，防止同拍先复活后免战损。

每笔已投入修理材料只资本化book，不另计Loss_destroy或Loss_action，不进eta分母/运输/出口分。B0及book向量统一按nmU累计分配，修复每步恢复的book价值恰等于本步投入结构/装机材料目录值；整机替换允许保留旧损坏组件但不得同时重复计book，安装后旧件作为零book废弃件销毁。修复不能把book加到高于初始B0；不可分/精度导致需求越界时该目标请求拒绝ERR_REPAIR_QUANTUM，玩家可选择整组件更换（扣完整新组件，旧组件剩余book记Loss_destroy一次）；该更换损耗与新件资本化分别对应两份实物。额外人工/电力支付实款且不资本化，也不产生维修消纳/贸易回执。

### `rift_era/rules/06_agent_interface.md`

#### 策略程序接口与沙箱隔离规范

状态：**`rift_era_rules_r9`（r6 冻结后按决策0014、0015、0016修订；实现与沙箱验收待完成）**。历史推导见 [proposals/F-sandbox-isolation-budgets-and-scalable-ipc.md](proposals/F-sandbox-isolation-budgets-and-scalable-ipc.md) 与 [decisions/0008_sandbox_isolation_and_ipc_quotas.md](decisions/0008_sandbox_isolation_and_ipc_quotas.md)（若与本章冲突以本章为准）。

---

##### 交付物、解包安全配额与零信任内核沙箱（`AR-031` 闭式规范）

###### 1. 压缩包交付配额与预解包安全校验

1. **交付形式与硬配额（全面闭合原 Q26）**：
   - 参赛方提交**一个 `.zip` 压缩包**，包内可含多个文件与子目录，可附带源码、数据表、预计算模型权重或查找表等任意静态文件，包根目录必须包含入口文件 `main.py`，由评测机以 `python3 main.py` 启动。
   - **压缩包与解包硬上限**：
     - `.zip` 压缩包文件体积上限：**`<= 512 MiB`**；
     - 解包后全部文件总大小上限：**`<= 2,048 MiB`（`2 GiB`，不限制单个文件大小，例如单个 `1.8 GiB` 的预计算权重文件完全合法）**；
     - 包内文件与目录总条目数上限：**`<= 4,096` 个条目**；
     - 单条目最大压缩比上限：**`<= 100 : 1`**。
   - **流式预检与防 Zip 炸弹**：评测机在解包落盘前先扫描中央目录（`ZipInfo`），并在流式解压时维护真实累计写入字节计数器；一旦发现绝对路径、`..` 路径穿越、符号链接（`symlink`）、硬链接、FIFO/设备节点、非 UTF-8 路径、大小写不敏感重名冲突、单条目压缩比 `> 100:1` 或累计解压字节 `> 2 GiB`，立即中止解包并判定提交包格式非法（`ERR_ARCHIVE_SECURITY`）。
   - **独立装载时限**：解包与只读目录挂载在启动策略子进程**之前**完成，享有独立的 **`10.0 s` 预装载墙钟时限**，**完全不计入**对局 `init` 阶段的 `15.0 s` 思考时限。

###### 2. Linux 内核级零信任沙箱隔离矩阵（`--official` 强制闭锁）

1. **命名空间与文件系统物理隔离**：
   - 正式评测运行于 Linux 宿主机，每个参赛策略在独立低权限用户与内核命名空间中运行：`unshare(CLONE_NEWUSER | CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWPID | CLONE_NEWIPC | CLONE_NEWUTS)`（通过 `bwrap` / OCI 沙箱容器封装）。
   - 解包后的选手目录与 Python 标准库以**只读绑定挂载（`MS_RDONLY | MS_NOSUID | MS_NODEV`）**映射至子进程根文件系统；工作目录 `/work` 与 `/tmp` 挂载为单局专属内存文件系统（`tmpfs`，容量上限 **`64 MiB`**，计入子进程总内存配额）；剥离全部宿主环境变量，网络命名空间完全空白（不含外部网卡，且禁止绑定 `lo` 回环套接字），物理隔绝裁判内存、随机 `seed`、对手源码及其他并发局目录。
2. **操作系统级硬资源配额（`cgroup v2` + `rlimit`）**：
   - **内存硬上限**：`memory.max = 1073741824`（**`1,024 MiB = 1 GiB`**），`memory.swap.max = 0`（严禁交换分区抖动；超限由内核直接触发 cgroup OOM 终止该子进程，不波及宿主机与裁判进程）；
   - **CPU 带宽配额**：`cpu.max = "100000 100000"`（单策略子进程严格绑定 **`1.0` 个物理核当量**，防止多线程抢占宿主机或其他座位 CPU）；
   - **进程与线程硬上限**：`pids.max = 5`（1 个主线程 + 至多 4 个工作线程，即子进程控制组内**总任务/线程数 `<= 5`**，与 `07_scoring_and_resources.md` 完全一致）。
3. **系统调用白名单过滤（经典 `seccomp-bpf` 可执行内核策略：对 `clone3` 返回 `ENOSYS` 回退 `clone` 标量寄存器检查，`AR-031`）**：
   - 仅允许调用 Python 标准库（包内自带的纯 Python 模块可正常 `import`），严禁调用外部语言模型、网络接口或第三方服务。
   - 针对标准库 `ctypes` 可能直接发起底层系统调用的风险，可信启动器完成唯一一次exec之后、执行用户main.py之前安装经典内核 **`seccomp-bpf` 过滤器**（仅检查 `struct seccomp_data` 中的系统调用号与标量寄存器参数 `args[0..5]`，不解引用用户态指针）：
     - **对 `clone3` 无条件返回 `ENOSYS`**：由于 `clone3` 的参数位于用户态结构体指针中，传统 `seccomp-bpf` 不读取指针内存，故直接对 `clone3` 返回 `ENOSYS`（触发 `glibc` `pthread_create` 标准回退至传统 `clone` 系统调用）；
     - **对 `clone` 直接检查标量标志寄存器 `args[0]`**：仅当 `(flags & CLONE_THREAD) != 0` 且未携带任何命名空间创建标志 `CLONE_NEW*` 时放行（且总线程数受 `cgroup v2 pids.max = 5` 硬上限约束），其余 `clone`、`fork`、`vfork` 一律拦截返回 `EPERM`；
     - **硬性拦截危险系统调用**：拒绝 `socket`、`socketpair`、`connect`、`bind`、`listen`、`accept`、`accept4`、`sendto`、`recvfrom`、`sendmsg`、`recvmsg`、二次 `execve`/`execveat`、`ptrace`、`process_vm_readv`、`process_vm_writev`、`mount`、`umount2`、`pivot_root`、`chmod`、`fchmodat`、`chown`、`perf_event_open`，并对 `kill`限制本进程；`tgkill`检查tgid为本进程，`tkill`默认拒绝（线程信号使用tgkill）；具体架构白名单须由引擎安全测试验证，不能笼统假定三种调用参数相同（否则返回 `EPERM`）。
4. **`--official` 正式评测强制闭锁（`Fail-Closed`）**：
   - 评测器在 `--official` 模式下启动前强制自检 `user/net/pid/mount namespaces`、`cgroup v2` 与 `seccomp-bpf` 可用性；若任一内核隔离原语缺失或权限不足，评测器**立即报错 `INFRA_FAULT` 并拒绝启动对局**，严禁退化为软限制运行。

---

##### 对局回放（裁判侧，策略不可见）

- 正式评测每局由裁判侧录制器只读记录回放（世界与各国状态每若干周期一帧、关键事件），格式见 [prototype/replay/REPLAY_FORMAT.md](prototype/replay/REPLAY_FORMAT.md)，归档要求见 [07 对局回放归档](07_scoring_and_resources.md)。
- 回放含世界 `seed` 与全部国家的隐藏真值，对局进行中与同批评测结束前不得进入任何策略子进程的观测、工作目录或 `stderr`；录制不得改变对局结果。
- 策略自身的 `stderr` 诊断日志环形缓冲上限 **`<= 4 MiB`**（严禁向对手泄露），不写入公开回放；参赛方故障（异常、超时、托管）的周期与明细写入评测报告与 `index.json`。

---

##### 时序窗口、帧同步序号与思考时间预算（`AR-030` 闭式规范）

对局总长为 **`28,800 Tick` = `5,760` 个决策窗口（每 `5 tick` 交互一次，`w ∈ {0..5759}`）= `2,880` 个工业周期（`c ∈ {0..2879}`）**：

1. **时限预算与单窗口硬上限**：
   - **初始化握手 `init`**：墙钟时限 **`15.0 s`**（适配 `512×512` 大地图解码与全局路网预计算），成功就绪需返回一行 `{"type": "ready"}`。
   - **单决策窗口 `obs -> orders`**：基础墙钟时限 **`0.5 s`**；另配整局共享、不回补的独立超时缓冲池 **`time_pool = 450.0 s`**（单窗口超出 `0.5 s` 的部分从池中精确扣除）。
   - **单窗口最大墙钟硬上限（`max_window_wall_s`）**：任何单个决策窗口的最大允许思考墙钟时间为 **`30.0 s`**（即实际窗口时限为 $\min(0.5 + \text{time\_pool},\, 30.0)\text{ s}$），防止策略在单窗口一次性耗尽全部 `450.0 s` 缓冲池导致对局挂起。
   - **单局累计总思考预算上限**：`3,600.0 s`（`60` 分钟）。
2. **窗口帧序号对齐、有界行缓冲与半行/脏行清理机制（彻底消除跨窗口错位与缓冲区无限增长，`AR-030`）**：
   - 裁判下发的每一帧观测均携带显式窗口序号：`"type": "obs", "window": w, "tick": 5*w, "cycle": w // 2`。
   - 策略输出的每一行命令 JSON **必须携带匹配的 `"window": w` 字段**：`{"type": "orders", "window": w, "orders": [...]}`。
   - **非阻塞定长环形缓冲与超长半行截断（`max_line_bytes = 256 KiB`）**：
     - 裁判进程通过 `epoll` 非阻塞读取策略 `stdout`，每个席位维护固定容量 **`512 KiB`** 的字节接收缓冲（单行合法上限 `max_line_bytes = 262,144` 字节 = `256 KiB`）；
     - **超长未换行字节截断**：若当前累积未遇到 `\n` 的半行字节数超过 `262,144` 字节，裁判**立即清空当前缓冲并置位 `discard_until_newline = True`**（后续读入的字节直接丢弃直至遇到下一个 `\n` 为止，绝不因为缺失换行符而无限扩张裁判内存），当窗记 `ERR_LINE_TOO_LONG` 并按空命令 `{}` 处理；
     - **跨超时半行清理**：若窗口 $w_0$ 超时截止时，接收缓冲内仍有未遇到 `\n` 的残留半行字节（`len(buf) > 0`），裁判立即清空该残留半行并置位 `discard_until_newline = True`，使得该超时帧后续吐出的半行尾部（直至下一个 `\n`）被自动丢弃，绝不污染下一窗口 $w > w_0$ 的首行 JSON 解析！
   - **超时迟到行有界清理预算**：在窗口 $w > w_0$ 读取该策略 `stdout` 时：
     - 若读到的完整 JSON 行满足 `"window" < w`（上一超时窗口迟到吐出的旧输出），引擎丢弃该迟到行，记告警 `ERR_STALE_WINDOW`，并继续读取下一行；但单窗口内最多清理 **`16` 条迟到行或累计 `1 MiB` 字节**（超出清理预算时直接排空管道当前可读字节，记 `ERR_PIPE_FLOOD` 并按 `{}` 处理当前窗口）；
     - 若读到 `"window" > w`，拒绝该行并记 `ERR_FUTURE_WINDOW`。
     由此在严格有界的 CPU 与内存开销下保证单次窗口超时**绝不会导致后续整局命令发生 off-by-one 窗口错位**！
3. **超时与崩溃托管**：
   - 参赛进程单窗口超时或输出非法 JSON 按空命令 `{}`（继续执行本地已生效持续计划）处理；累计超时未响应达 `50` 次、子进程崩溃/OOM 或耗尽 `time_pool` 后，剩余窗口自动以空命令托管跑完本局并按实际国力计分。

---

##### 紧凑观测编码、动态实体上限与增量自愈同步（`AR-023`、`AR-031`）

下行逻辑消息分为init、obs和end；init及全量snapshot按11§4分块下发，每块是一条JSON记录。单块上限256KiB、逻辑快照整体上限16MiB；不能因管道缓冲区小于快照就丢字段或截断。完整接收后才启动本窗口策略计时，超内部上限报INFRA_FAULT。

1. **动态实体上限**：数值唯一来源为 [runtime_rules.json](data/runtime_rules.json) 的limits，下表为对应口径；达到上限后拒绝新建，返回ERR_ENTITY_CAP_EXCEEDED，不删除既有实体，不限制自然人口。

| 对象 | limits字段 | 上限 | 作用域 |
|---|---|---:|---|
| 设施（含在建，S1–S5及P110） | `facilities_per_nation` | 512 | 国 |
| 采掘场（G1/G2） | `mines_per_nation` | 128 | 国 |
| 走廊（所有国家/城邦合计） | `corridors_global` | 4096 | 全世界 |
| AI模型 | `models_per_nation` | 16 | 国 |
| 编队 | `formations_per_nation` | 64 | 国 |
| 在途Shipment（含返程/滞留/迁移） | `shipments_per_nation` | 512 | 国 |
| 活跃挂单 | `active_orders_per_nation` | 256 | 国 |
| 生效合同 | `contracts_per_nation` | 128 | 国 |
| 持续计划 | `plans_per_nation` | 64 | 国 |
| 可见及历史轨迹 | `visible_tracks_per_observer` | 8192 | 观测者 |

设施最多两产线，因此产线总数最多1024条/国；走廊只使用全局4096段上限，不再另设512段/国。调蓄水库按公共设施槽计入Facility，不再与矿场重复计Mine。模型满额须先prune，不能删除正在部署或在训基座。命令去重只保存永久单调水位last_command_seq；最近256条回执可作有界诊断缓存，淘汰回执不降低水位、不恢复旧ID的执行资格。

上述数量限制不构成“引擎恒≤64MiB”证明。序列化按256KiB分块、16MiB总额处理，实际引擎内存峰值及压力测试仍待实现阶段验收；不另承诺1.5MiB或2MiB的快照硬上限。

2. **三类下行消息内容**：
   - **`init`（常规体积约 `400..600 KiB`）**：包含规则版本号、采用调色板+游程编码（RLE）的 L1 `512×512` 静态地理栅格、L2 `420..540` 分区与走廊邻接图、本国身份、完整科技与工业目录、静态目录影子价值表 $w_g^{\text{cat}}$（来自 [`data/scoring.json`](data/scoring.json)）、开局资产与时限配额说明；严禁包含世界 `seed` 与未勘探区隐藏真值。
   - **`obs`（每 `5 tick` 一次，常规增量体积约 `20..40 KiB`）**：推送本窗口发生变化的本国账目、分枢纽分锁仓库存（`available / locked_order / locked_escrow / locked_build / next_available / in_transit`）、产线与维护欠账、科研进度、物流任务、人口与治理三级预警码、可见外部目标（附冻结快照 `(source, observed_tick, last_region, quality_q, est_lo, est_hi)`）、上一窗口末集合竞价出清价、外交提案及命令回执。
   - **实体版本、销毁/脱锁分离与自愈快照（`AR-023`）**：
     - 本国实体使用内部ID；外国实体只能发观测者独立接触别名和可见快照版本，见11§4，不能暴露创建国内部seq；
     - **`deleted_ids`**：仅列出本国已销毁/退役实体，以及在**本窗口正处于本国有效视野内（$q > 0$）被目视确认摧毁**的外国实体 ID；
     - **`lost_contact_ids`**：列出上一窗口可见、本窗口脱离传感器覆盖（$q = 0$）进入迷雾的外国实体 ID（迷雾中死亡的外国实体绝不进入 `deleted_ids`）；
     - **`expired_track_ids`**：列出老化后置信度跌破 $q(t) < 0.05$ 被归档清理的历史轨迹 ID；
     - 每24个窗口（120tick）下发一次可见权限内全量对齐快照；按上述256KiB/16MiB协议分块，不使用旧版1.5MiB/2MiB限额。

---

##### 高层持续计划（Standing Plans）与十一类命令体系（`AR-030` 闭式规范）

###### 1. 十一类命令总表与 `BASE` vs `C10` 持续计划边界

全系统命令统一划分为 **11 个标准类别（`kind`）**，单窗口最多提交 **`256` 条命令（行长 `<= 256 KiB`）**：

| 类别 (`kind`) | 包含的操作码 (`op`) | 核心语义 |
|---|---|---|
| `research` | `set_focus`, `validate_project`, `set_backup_hub` | 设定在研科技焦点、主研枢纽、保密档位（`open/standard/classified`）、启动工程验证及 `R08` 异地备份枢纽 |
| `industry` | `build_facility`, `upgrade_facility`, `demolish_facility`, `set_line`, `warehouse_expand`, `remediate_pollution` | 建造/升级/拆解 `S1–S5` 设施、`G1–G2` 采掘场、`P110` 住宅区与 `L12` 桥隧/人工岛；配置产线配方、模式（`general/specialized/automated/flexible/additive/high_temp/gene_edited`）、本地目标库存 `target_stock_mU` 与附属模块（`sensor/carbon_capture_unit/ai_core/quantum_module`）；扩建枢纽公共仓容；投放 `V02` 修复剂 |
| `logistics` | `market_bid`, `market_ask`, `forward_contract`, `route_shipment`, `corridor_policy`, `storage_mode`, `plant_maintenance` | 区域商品集合竞价限价买/卖单；`F03` 远期交割合约（交割期 $\ge 10$ 周期，双边锁定 `20%` 保证金）；创建点对点/循环运输任务；设置走廊通行权档位与过境费率；配置 `E04/抽蓄` 储能模式（`auto` 或手动曲线）；调整电站计划检修窗口（`-20..+20` 周期） |
| `military` | `deploy_formation`, `refit_formation`, `formation_task`, `hypersonic_strike`, `asat_strike` | 组建纯域编队（`Land/Sea-Surface/Sea-Sub/Air`）；在枢纽执行双槽位改装（槽位 A/B）；下达机动/驻防/进攻任务、交战姿态（`preserve/assault/bombard`）、补给源绑定与撤退阈值 `retreat_loss_mU`；发射 `N10` 高超声速弹或 `N12` 反卫星导弹 |
| `governance` | `fiscal_policy`, `set_regime`, `academy_train`, `mobilize`, `autonomy`, `power_priority`, `power_price_cap`, `climate_intervention`, `conditional_plan` | 设定综合税率与预算；切换互斥制度组（`R10/R12` 科学制度、`F07/F08` 经济体制）；下达 `R02` 学院培训计划（普工→技工→工程师）；紧急动员与地方自治留成 `Autonomy`；重排 `B1–B4` 负荷优先级与设定电价上限；执行 `V08` 区域气候干预；配置 `C10` 跨系统条件触发计划 |
| `diplomacy` | `propose_contract`, `accept_contract`, `reject_contract`, `terminate_contract`, `declare_war`, `city_state_treaty` | 九类有限谓词合同提案、签署、拒绝与可撤销条款终止；正式宣战（`declare_war`）；与中立城邦签署合资/港务/保护国协议 |
| `intelligence` | `radar_toggle`, `orbital_launch`, `intel_op`, `cyber_op`, `steal_model` | 雷达/电战开关与轨道发射；S02仅被动监听。intel_op执行S06假目标或C12密码分析；cyber_op执行S03/S08；steal_model仅按S03窃取，不附加S06或S07权限。 |
| `finance` | `stock_order`, `ipo`, `secondary_offering`, `dividend`, `bond_issue`, `bond_order`, `fx`, `central_bank`, `export_control` | 证券集合竞价买/卖/融券/平仓单；国家公司一级市场 `IPO` 与 `C30` 二级增发；设定分红率；发行主权债券与二级交易；外汇即期兑换；央行利率/印钞/干预/钉住/资本管制；高端芯片与加速器出口管制 |
| `ai` | `train`, `deploy`, `model`, `prune_model`, `service_offer`, `service_bid`, `license_offer`, `license_accept` | 启动大规模训练运行；分配 8 类算力预算；指定当前激活部署模型或清理旧模型；挂出/买入 AI 推理服务；挂出/接受模型权重或精标数据授权 |
| `trade` | `export_offer`, `buy_from`, `pool_buy`, `pool_sell` | 国家间双边挂牌出口报价（锁入 `locked_escrow`）与定向接受买单；向世界池按双向点差价（r9：买 `11.5·w_cat`、卖 `8.5·w_cat` RU）买/卖实物（02 §NPC市场） |
| `cancel` | `cancel_by_id` | 按 `target_id` 终止本国有权取消的未成交挂单、在途训练、施工或持续计划 |

- **`BASE` 持续计划与 `C10` 条件触发计划的严格边界**：
  - **`BASE` 基础持续计划**：所有国家开局默认支持单产线连续排产与本地目标库存停机阈值（`set_line.target_stock_mU`）、循环班列按固定周期发车（`route_shipment.repeat_cycles`）、央行利率/干预常设指令以及编队撤退损耗阈值（`retreat_loss_mU`）。
  - **`C10` 智能调度系统（需枢纽装机 `ai_core×1`）**：解锁 `governance / conditional_plan`，允许设置至多 `32` 条跨系统条件触发规则 `{"trigger": {"metric": "market_price|grid_price|hub_stock", "comparator": "<=|>= ", "threshold_mU": ...}, "action": <Order>}`，当枢纽在线且未受S03/S08冻结时，每个决策窗口首tick的P1按上个窗口已可见快照判定一次；每计划每窗口最多一次，冷却至少5tick。

###### 2. 命令参数域、Schema 与 `P1` 预锁校验表（`AR-009`、`AR-024`、`AR-030`）

下表完整定义各类命令操作码（新增施工/部署操作见下方补充表）的必填字段、参数类型/取值域及 `P1` 预锁校验规则（任何类型不符或超出定义域的字段在 `P1` 入口返回 `ERR_SCHEMA`）：

| 类别 / `op` | 必填与可选字段（含类型与取值域） | 语义与 `P1` 预锁校验规则 |
|---|---|---|
| `research` / `set_focus` | `line_id: str`, `tech_id: str\|null`, `sec_mode: "open"\|"standard"\|"classified"` | 绑定实验室产线在研项目（`null` 为待机）；校验 `requires_all/any`（未满足返 `ERR_TECH_LOCKED`） |
| `research` / `validate_project` | `line_id: str`, `tech_id: str` | 启动已完成理论阶段的科技工程验证；`6` 阶须在装有 `R09` 的 `S5` 枢纽进行（否则返 `ERR_SITE_INCOMPATIBLE`） |
| `research` / `set_backup_hub` | `primary_hub: str`, `backup_hub: str` | 需 `R08` 且备份枢纽装有 `computing_equipment×1 + communication_equipment×1` |
| `industry` / `build_facility` | `hub_id: str`, `facility_type: str`（industry.json厂类或public）, `profile_id: "S1".."S5"\|"G1"\|"G2"\|"P110"\|"L06_canal"\|"L06_tunnel"\|"L06_dam"\|"L12_bridge"\|"L12_island"`, `good?: str`, `use_modular_mU?: int (0..500)` | 校验科技前置、分区地形/槽位上限与 `512` 座设施硬上限；在 `P1` 预锁首期施工建材入 `locked_build` |
| `industry` / `upgrade_facility` | `facility_id: str`, `target_profile: "S2".."S5"\|"G2"` | 校验所有权、科技前置与升级建材库存，预锁建材后转入改造工期 |
| `industry` / `demolish_facility` | `facility_id: str` | 校验所有权且本地无本tick战斗；拆解耗时 `2` 周期，返还直接消耗钢/铜的 `50%` 并记入 `Loss_demolish` |
| `industry` / `set_line` | `line_id: str`, `recipe: str\|null`, `mode: "general"\|"specialized"\|"automated"\|"flexible"\|"additive"`, `high_temp?: bool`, `gene_edited?: bool`, `target_stock_mU?: int (>=0)`, `addons?: list["sensor"\|"carbon_capture_unit"\|"ai_core"\|"quantum_module"]` | 校验配方/模式科技前置与设施等级上限；首次装机从 `available` 一次性扣除 `installed` 及模式/附属模块装机件 |
| `industry` / `warehouse_expand` | `hub_id: str`, `modules: int (1..10)` | 每模块消耗 `steel×4 + cement×6`，完工后该枢纽公共仓容 `+500,000 mU`（`+500` 单位） |
| `industry` / `remediate_pollution` | `region_id: str`, `amount_mU: int (>=0)` | 需 `V02`；从所属枢纽 `available` 预锁并投放 `remediation_agent`（足额 `1000 mU` 触发额外 `+2.0%/周期` 衰减与污染惩罚减半） |
| `logistics` / `market_bid` | `region_market: str`, `good: str`, `qty_mU: int (>0)`, `limit_price_mU: int (>0)`, `expire_cycles: int (1..20)` | 区域商品集合竞价买单；在 `P1` 按 `qty_mU * limit_price_mU / 1000` 全额预锁买方现金入 `locked_order` |
| `logistics` / `market_ask` | `hub_id: str`, `good: str`, `qty_mU: int (>0)`, `limit_price_mU: int (>0)`, `expire_cycles: int (1..20)` | 区域商品集合竞价卖单；在 `P1` 从 `available` 全额预锁商品入 `locked_order` |
| `logistics` / `forward_contract` | `counterparty: str`, `good: str`, `qty_mU: int (>0)`, `strike_price_ru_mU: int (>0)`, `delivery_cycle: int (c+10\|c+20\|c+50)`, `delivery_hub: str` | 需双方解锁 `F03`；签署时双边各预锁合同名义价值 `20%` 的初始保证金入 `ForwardMargin[p]` |
| `logistics` / `route_shipment` | `origin_hub: str`, `dest_hub: str`, `corridor_path: list[str]`, `good: str`, `qty_mU: int (>0)`, `carrier_recipe: "manual"\|"P036"\|"P037"\|"P052"\|"P053"\|"P059"\|"P060"`, `repeat_cycles?: int (0..100)` | 校验路径连通性、走廊通行权、整数台运载工具及全程燃料/电力，在 `P1` 预锁货物与全程燃料后发车 |
| `logistics` / `corridor_policy` | `corridor_id: str`, `target_nation: str`, `access_tier: 0..3`, `toll_rate_bp: int (0..2000)` | 设定本国控制走廊对他国的通行权档位（`0` 禁行、`1` 商贸、`2` 军需、`3` 部队过境）与过境费率 |
| `logistics` / `storage_mode` | `facility_id: str`, `mode: "auto"\|"charge"\|"discharge"\|"idle"`, `power_mU?: int (>=0)` | 配置 `E04` 电化学储能或抽水蓄能运行模式（`auto` 引用截至上一周期末近 10 周期中位电价） |
| `logistics` / `plant_maintenance` | `facility_id: str`, `shift_cycles: int (-20..20)` | 调整电站计划检修窗口偏移量（推迟超 `20` 周期后强迫停运率 `×3`） |
| `military` / `deploy_formation` | `hub_id: str`, `domain: "Land"\|"Air"\|"Sea-Surface"\|"Sea-Sub"`, `units: dict[str,int]`, `crew_mU?: int (>0)` | domain枚举只取military.json的domain_channel键；unit_id只取units键，整数台且全属指定域。crew可选断言值须等于单元定额和；混域拒绝ERR_MIXED_DOMAIN_FORMATION，未知域/单元拒绝ERR_SCHEMA；实际扣整机和兵员。 |
| `military` / `refit_formation` | `formation_id: str`, `slot_a: str\|null`, `slot_b: str\|null` | 编队须驻停友方枢纽；从枢纽库存扣除改装模块并停机改装 `2` 周期 |
| `military` / `formation_task` | `formation_id: str`, `task: "move"\|"garrison"\|"attack"\|"escort"\|"patrol"`, `target_region: str`, `posture: "preserve"\|"assault"\|"bombard"`, `supply_hub: str`, `retreat_loss_mU: int (100..900)` | 下达编队机动/作战指令、交战姿态、补给源枢纽与自动撤退战损阈值 |
| `military` / `hypersonic_strike` | `origin_hub: str`, `target_id: str`, `missile_qty: int (1..20)` | 需 `N10`；从发射枢纽扣除 `hypersonic_missile × missile_qty`（`P098`），`1 tick` 跨区打击高价值目标 |
| `military` / `asat_strike` | `origin_hub: str`, `target_sat_id: str` | 需 `N12`；消耗 `hypersonic_missile×1 + guidance_module×1` 拦截敌方在轨节点（产生轨道碎片惩罚） |
| `governance` / `fiscal_policy` | `tax_rate_bp: int (500..5000)`, `welfare_budget_mU: int (>=0)`, `maint_budget_mU: int (>=0)` | 设定名义税率tau_tax（5%..50%）；F01与封顶后的有效税率按02计算、`F05` 社会保障实付预算与公共设施维护预算 |
| `governance` / `set_regime` | `group: "science_doctrine"\|"economic_doctrine"`, `choice_tech_id: str` | 切换互斥制度或路线组（需已解锁目标科技；`science_doctrine` 过渡 `40` 周期，`economic_doctrine` 过渡 `60` 周期） |
| `governance` / `academy_train` | `hub_id: str`, `track: "general_to_skilled"\|"skilled_to_engineer"`, `trainees_mU: int (0..5000)` | 需 `R02` 学院设施；培训人员实际退出岗位并锁入training人口池，不能同时生产/迁移/征兵；单座学院并发培训上限 `5.0` 人口单位（`5000 mU`），耗时 `6` 或 `12` 周期 |
| `governance` / `mobilize` | `enabled: bool` | 全国紧急劳动动员，2周期爬坡、至少4周期；军职征入由deploy_formation固定crew处理，不能重复征召 |
| `governance` / `autonomy` | `region_id: str`, `autonomy_mU: int (0..500)` | 设定分区地方财政留成比例 `Autonomy_r ∈ [0, 50%]`（提升地方支持度恢复，同比例减少上缴国库税基） |
| `governance` / `power_priority` | `priority_order: list["B1"\|"B2"\|"B3"\|"B4"]` | 必须为 `["B1","B2","B3","B4"]` 的 4 元全排列置换（否则返 `ERR_SCHEMA`）；设定本国第 `1..4` 电力调度秩次 |
| `governance` / `power_price_cap` | `cap_price_mU: int (5000..50000)` | 设定本国用户侧电价上限 $\bar{\lambda}_{\text{cap},p} \in [5.0, 50.0]$（本币/电） |
| `governance` / `climate_intervention` | `target_region: str`, `mode: "enhance"\|"suppress"` | 需 `V08`；持续 `60` 周期（冷却 `120` 周期），每周期扣 `remediation_agent×2 + 10.0 B3电` |
| `governance` / `conditional_plan` | `hub_id: str`, `metric: "market_price"\|"grid_price"\|"hub_stock"`, `ref_id: str`, `comparator: "<="\|">="`, `threshold_mU: int`, `action: dict`, `cooldown_ticks: int (>=5)` | 需 `C10` 且枢纽装有 `ai_core×1`；单窗口最多触发 `1` 次，冷却至少 `5 tick`（`1` 窗口） |
| `diplomacy` / `propose_contract` | `counterparty: str`, `clause_type: 1..9`, `params: object（仅03固定合同schema，不接受任意字段）`, `duration_cycles: int (10..720)` | 提交九类有限谓词结构化合同提案（含商品互换、通行权、主权贷款、研发合资、停火、防务等） |
| `diplomacy` / `accept_contract` | `proposal_id: str` | 接受对方发出的未过期合同提案，在 `P1` 锁定首期交割义务后正式生效 |
| `diplomacy` / `reject_contract` | `proposal_id: str` | 拒绝未生效提案（无信用惩罚） |
| `diplomacy` / `terminate_contract` | `contract_id: str` | 终止既有合同；若未满足合同约定的免责终止谓词，按单方撕约扣减 `Credit_p` |
| `diplomacy` / `declare_war` | `target_nation: str` | 按03§0统一P1关系状态机向国家或独立城邦宣战；同拍双方声明均为aggressor，盟友不自动参战；违约与C26/C27同该节 |
| `diplomacy` / `city_state_treaty` | `city_state_id: str`, `treaty_kind: "resource_jv"\|"port_lease"\|"protectorate"`, `aid_ru_mU: int (>=0)` | 与中立城邦签署资源合资、港务租借或保护国协议（须满足对应亲和度阈值 `0.35 / 0.50 / 0.65`） |
| `intelligence` / `radar_toggle` | `entity_id: str`, `active: bool`, `ew_mode?: "passive"\|"jamming"` | 切换雷达或 `G09` 电子战模块主动开机/静默状态（主动开机提升侦测但暴露自身辐射源） |
| `intelligence` / `orbital_launch` | `hub_id: str`, `payload: "satellite"\|"orbital_platform"`, `orbit_plane: 0..2`, `slot: 0..7`, `berth: 0..1`, `use_reusable: bool` | 从 `S3/S5` 发射场扣除载荷整机与燃料（或 `P096 reusable_launcher`）发射入轨；基础仅berth=0，berth=1须全球已扩容且本国N12，同位争抢按03哈希，未获位不扣载荷 |
| `intelligence` / `intel_op` | `target_region: str`, `op_kind: "S06_decoy"\|"C12_cryptanalysis"`, `reported_strength_mU?: int (0..10000000)`, `reported_type?: str`（military.json unit_id） | 仅S06假目标（cyber_suite .1）或C12密码分析，条件和成本见03/11；S02是被动监听。其他op_kind返回ERR_SCHEMA。 |
| `intelligence` / `cyber_op` | `target_nation: str`, `target_hub: str`, `op_kind: "S03_infiltrate"\|"S03_steal_tech"\|"S08_paralyze"` | 按03执行S03渗透/窃密或S08瘫痪；S07只有被动防御，不提供攻击命令。其他op_kind返回ERR_SCHEMA。 |
| `intelligence` / `steal_model` | `target_nation: str`, `target_hub: str` | 需 `S03`；对敌方数据中心发起模型权重窃取，成功获最高模型 $\gamma = 0.70$ 能力副本 |
| `finance` / `stock_order` | `company: str`（`<国>-<行业>`）、`side: "buy"\|"sell"\|"short"\|"cover"`、`qty: int (>0)`（股）、`limit_price_mU: int (>0)`、`margin: bool`、`expire_cycles: int (1..20)` | 进入下一次证券集合竞价：`margin=false` 的现货买单（`buy`）按 **`100%` 挂单本金（`qty × limit_price_mU` + 预估手续费）** 全额预锁买方现金（现货卖单 `sell` 100% 预锁自由持仓股份）；仅当 `margin=true`（融资买入）或 `side="short"`（融券卖空，均需本国已解锁 `F03`）时，按 **`50%` 初始保证金**预锁现金，资金或股份不足返回 `ERR_INSUFFICIENT_CASH` 或 `ERR_INSUFFICIENT_STOCK` |
| `finance` / `ipo` | `company: str`、`qty: int`（累计 $\le 490,000$ 股）、`min_price_mU: int (>0)` | 需 `F01`；仅限本国公司，从国库所持 `1,000,000` 原始股中向市场公开发售，募资入国库 |
| `finance` / `secondary_offering` | `company: str`、`qty: int`（每 100 周期 $\le 100,000$ 股，外部总持股累计 $\le 490,000$ 股）、`min_price_mU: int (>0)`、`target_facilities: list[str]` | `C30`；需 `F01` 且该公司已 IPO；总股本保持 `1,000,000` 股不变，从国有股释出，募资锁入 `CapexEscrow[p, k]` 专户，仅可用于所列本行业设施建设 |
| `finance` / `dividend` | `company: str`、`payout_mU: int`（`0..1000`，代表 `0..100%`） | 仅控股国（国有股 $\ge 51\%$）；仅对当期实现现金流正利润 $\Pi_{k,\text{cash}} > 0$ 分红 |
| `finance` / `bond_issue` | `term: 20\|50\|100`、`face_mU: int (>0)`、`min_price_mU: int (>0)` | 需 `F02`；受 `40 × max(mean_tax_20, 25)` 主权债上限约束，超限返回 `ERR_NO_PERMISSION` |
| `finance` / `bond_order` | `bond_id: str`、`side: "buy"\|"sell"`、`qty_mU: int (>0)`、`limit_price_mU: int (>0)` | 二级市场交易，预锁 100% 资金或债券面值份额 |
| `finance` / `fx` | `side: "buy_ru"\|"sell_ru"`、`amount_mU: int (>0)`、`currency: str` | 即时按当周期汇率与 `WorldClearPool` 结算（扣除手续费与资本管制费，受池余额上限约束） |
| `finance` / `central_bank` | `rate_bp: int`（`0..2000`，储备国下限 `-100`）、`issue_mU: int`（0≤数值≤2%全球本币存量M_p）、`intervene_ru_mU: int`、`peg: int (>0, RU每本币的mU)\|null`、`capital_control_bp: int`（`0` 或 `100..500`） | 需 `F02`；持续计划，直至被 `replaces_id` 更新覆盖 |
| `finance` / `export_control` | `goods: list[str]`（加速器、高端芯片 ID 列表）、`targets: list[str]` | 即时生效；若导致对守约方的既有合同断供，按主观违约扣减信用 |
| `ai` / `train` | `hub_id: str`, `alloc_compute_mU: int (>0)`、`cycles: int`（$\ge 5$）、`base_model: str\|null`、`max_price_mU: int (>0)` | 需 `AI02`；纳入算力总预算，中途 `cancel` 将 `50%` $C_{\text{run}}$ 存为检查点模型 |
| `ai` / `deploy` | `hub_id: str`, `research: int`、`production: int`（附 `lines: list[str]`，须全在hub_id）、`finance: int`、`cyber: int`、`market: int`、`align: int`、`grid: int`（各为非负算力 `mU`） | 与本Hub的train.alloc_compute_mU合计≤Cbar[hub_id]（超上限返回ERR_CAPACITY_EXCEEDED；全国总量不足不是唯一校验）；无对应里程碑的项须为 `0`，否则返回 `ERR_TECH_LOCKED` |
| `ai` / `model` | `active_model: str`（`model_id`） | 指定当前用于推理/运营部署的模型版本 |
| `ai` / `prune_model` | `model_id: str` | 删除指定非激活历史模型版本以释放 `16` 个模型槽位上限 |
| `ai` / `service_offer` | `qty_mU: int (>0)`、`price_ru_mU: int (>0)` | 需 `AI04`；每单位占用 `1000 mU` `market` 部署算力 |
| `ai` / `service_bid` | `qty_mU: int (>0)`、`max_price_ru_mU: int (>0)`、`use: "research"\|"production"\|"finance"\|"cyber"` | 买入他国推理服务（需买方自身已解锁目标 `use` 对应里程碑） |
| `ai` / `license_offer` | `kind: "weights"\|"data"`、`price_ru_mU: int (>=0)`、`target: str\|null` | 持续挂牌；数据授权仅限本国人工精标数据 $D_{\text{cur}}^{\text{human}}$ |
| `ai` / `license_accept` | `seller: str`、`kind: "weights"\|"data"`、`max_price_ru_mU: int (>0)` | 需 `AI01`；按来源国去重高水位计入 $D_{\text{lic\_from}}$ |
| `trade` / `export_offer` | `hub_id: str`, `good: str`、`qty_mU: int (>=0)`、`price_ru_mU: int (>0)` | 国家间双边卖单；立即从 `available` 锁入 `locked_escrow` |
| `trade` / `buy_from` | `offer_id: str`, `seller: str`、`good: str`、`qty_mU: int (>0)`、`max_price_ru_mU: int (>0)` | 接受双边卖单，按RU付款并在卖单Hub原地过户，买方须另安排Shipment |
| `trade` / `pool_buy` | `hub_id: str`（本国主权Hub）、`good: str`（库存货）、`qty_mU: int (>0，整件货为1000的倍数)` | 从世界池买（r9 单位买价 `ceil(11.5·w_cat·1000)` mU RU），P1锁本国RU `reserves`，同tick P5按P5开始时的世界库存出清，未成交退款；每国每货每周期买入≤40单位（超出返回 `ERR_CAPACITY_EXCEEDED`）；货到该Hub `next_available`，原产标签保留且不得含对本国禁运的原产批次 |
| `trade` / `pool_sell` | `hub_id: str`（本国主权Hub）、`good: str`、`qty_mU: int (>0)` | 卖给世界池（r9 单位卖价 `floor(8.5·w_cat·1000)` mU RU），P1锁该Hub真实可用库存，P5按世界池RU余额与全部国家全部货物同批同比缩量成交，RU入本国 `reserves`（公司产权批次入对应公司账户）；每国每货每周期卖出≤40单位 |
| `cancel` / `cancel_by_id` | `target_id: str` | 按 `target_id` 终止本国有权取消的未成交挂单、在途训练、施工或持续计划（不存在或已完结返 `ERR_UNKNOWN_TARGET_ID`） |

```json
{"type":"orders","window":14,"orders":[{"id":"101","kind":"industry","op":"set_line","line_id":"own-line-8","recipe":"P015","mode":"general","target_stock_mU":20000}]}
```

###### Round 4 新增及补齐操作

| kind/op | 字段 | 执行 |
|---|---|---|
| logistics/build_corridor | origin_hub,dest_hub: str; mode: road/rail/river/sea/air/grid/water; level:1或2; path_cells: list[int] | 两端权限、02科技/材料/工期校验，按路径格长扣料；不是仅设置既有边通行权 |
| industry/build_mine | hub_id,deposit_id,good: str; level:G1/G2 | 必须本地真实矿脉；runtime_rules定额及02建设维护 |
| industry/install_system | hub_id:str; system_id:str（见下表） | 本地公共槽装机，按固定成本扣库存，2周期完工，未满足前置拒绝 |
| industry/plant_toggle | facility_id:str; online:bool | 变更本国电站设施（05状态机处理）或采掘场（`mine_id`，r9支持暂停/恢复采掘与取水）运行开关 |
| industry/refill_accelerators | facility_id:str; qty:int(1..50) | 同代际空位装整台，保留各批日期，不重置原芯片寿命 |
| military/disband | formation_id:str | 仅友好Hub，幸存crew归原技能池、完好装备保留HP回库，不能刷新健康 |

system_id及实物：reservoir（A01，cement20+steel5，200蓄水）；academy（R02，lab_supplies2）；radio_backbone（C02，communication_equipment1，连接相邻有公路的同类Hub）；smart_grid（E07，control_module1）；fusion_sensor（C08，computing_equipment1）；environment（V01，sensor1）；water_recycle（V04，basic_parts2+control_module1，2电/周期）；climate_model（V06，computing_equipment1，2电/周期）；counterintel（S04，communication_equipment1+crypto_module1，1电/周期）；resilience（S07，control_module1+crypto_module1，1电/周期）；crypto（S01，crypto_module1）；post_quantum（S05，chip2升级已有crypto）；listening（S02，communication_equipment2）；automated_terminal（L07，automation_module2+communication_equipment1）；launch_site（N06，S3/S5公共槽，communication_equipment1+computing_equipment1）；big_science（R09，S5公共槽，computing_equipment2，持续40电）；closed_ecology（A12，已有water_recycle并具P030/P090，control_module2，4电）。未另列电耗的通信/监测装机均.1电/周期B0；水库无电但操作者1劳动/周期。装机占已有S1公共槽；S5特例按要求，不能把一条生产线和公共槽重用。

所有command公共seq、金额、数组、嵌套、分页、动态实体上限以11和runtime_rules为准。旧版示例任意字符串id不再可执行。此表是设计schema，完整验证器和超限协议测试留到正式引擎验收。


---

##### 逐条原子性、幂等替换、乐观并发版本与标准回执码（`AR-030`）

1. **逐条原子、幂等去重与同批多次 `replaces_id` 顺序替换规则**：
   - 同批命令按本国提交顺序 `order_index = 0 .. K-1`（同优先级下严格保序）逐条校验并锁定预算；单条命令被拒绝不连坐同批其余合法命令。
   - **新建幂等保护**：每国命令id是从1开始的单调整数seq（可序列化为十进制字符串）。同帧按数组顺序处理，每个可解析seq须大于last_command_seq；否则返回ERR_DUPLICATE_ID。新seq进入处理时即推进水位，之后即使业务校验REJECTED也不能用该seq重试。最近回执缓存与去重资格无关；永久水位不淘汰。
   - **持续计划更新（`replaces_id`）与同批链式/冲突替换**：修改已生效的持续计划时，客户端须生成高于最高已处理seq的新 `id` 并传入 `"replaces_id": "<old_id>"`。仅当新命令通过全部权限与资源校验被 `ACCEPTED` 时，原持续计划 `<old_id>` 被原子替换终止；若新命令校验失败被 `REJECTED`，原持续计划 `<old_id>` 保持原状继续运行。若同一批次内有两条命令 $i < j$ 均指向同一个 `"replaces_id": "101"`，且命令 $i$（`id = "102"`）已被 `ACCEPTED`（此时 `"101"` 已注销），则随后的命令 $j$ 因目标 `"101"` 已不存在而返回 `ERR_UNKNOWN_TARGET_ID`（若需在同批内连续更新，命令 $j$ 须指定 `"replaces_id": "102"`）。
2. **乐观并发版本校验（`expected_version`）**：
   - 针对设施、产线、编队等可能因战损或故障在同一窗口发生状态变化的动态实体，命令可选携带 `"expected_version": v`（整数）。若引擎在 `P1` 校验该命令时实体的当前 `entity_version != v`，则拒绝该命令并返回 `ERR_STALE_VERSION`。
3. **回执状态与标准错误码**：
   - 命令生命周期状态：`ACCEPTED / WAITING_RESOURCE / EXECUTING / COMPLETED / CANCELLED / REJECTED`。
   - 标准错误码：`ERR_SCHEMA`、`ERR_LINE_TOO_LONG`、`ERR_PIPE_FLOOD`、`ERR_STALE_WINDOW`、`ERR_FUTURE_WINDOW`、`ERR_DUPLICATE_ID`、`ERR_UNKNOWN_TARGET_ID`、`ERR_STALE_VERSION`、`ERR_NO_PERMISSION`、`ERR_NO_VISIBLE_TARGET`、`ERR_NOT_AT_WAR`、`ERR_REPAIR_QUANTUM`、`ERR_TECH_LOCKED`、`ERR_CAPACITY_EXCEEDED`、`ERR_INSUFFICIENT_CASH`、`ERR_INSUFFICIENT_STOCK`、`ERR_ASSET_ALREADY_PLEDGED`、`ERR_MIXED_DOMAIN_FORMATION`、`ERR_SITE_INCOMPATIBLE`、`ERR_CORRIDOR_BLOCKED`、`ERR_ENTITY_CAP_EXCEEDED`、`ERR_WINDOW_ORDER_CAP`。
4. **基础设施故障隔离**：
   - 裁判引擎异常、内核沙箱自检失败、参考策略启动失败或宿主机资源枯竭一律归入 `INFRA_FAULT` 并使整批正式评测作废重跑，严禁伪装成玩家命令超时或计零分。

##### 原型与安全边界

本轮没有实现沙箱或协议解释器。16MiB分页快照、固定接收环、进程/内存硬限额的设计必须在正式引擎做压力与对抗测试；不能用原型进程内执行证明这些约束已经落地。具体可信启动顺序见11§4。


额外金融与补员命令：`finance/fx_short {currency, amount_mU>0}`、`finance/fx_cover {currency, amount_mU>0}`，需F03，按02真实贷款/抵押/还款；`military/reinforce {formation_id, unit_index, crew_mU>0}`仅友好Hub、上限为该单位标准crew缺额，按同技能实际从人口池划入，训练2周期内不增战力。`set_line`的厂类只能与建成facility_type一致，首次选择public槽转生产需完整改造成本，不能免费反复改用途。


##### Round 6 动作与参数补充（OR-003～005/009/017）

| kind/op | 必填/可选字段 | 语义与校验 |
|---|---|---|
| military/blockade | formation_id,edge_id:str; target_nations:list[str]（1..8） | 03§7合法位置/域/补给、必须WAR目标，每编队一边；生成持续计划，实际每tick按07付损耗 |
| military/interdict | formation_id:str; contact_id\|shipment_track_id:str | 只接受本国当前可见（q≥0.2，见 `military.shipment_contacts`）且在编队有效射程跳数内的在途接触别名，运输者及货主均须WAR；共享射击预算，不打中立第三方，03§7结损 |
| industry/repair_asset | asset_id:str; target_health_mU:int(1..1000); work_hub_id:str | 自有/获授权本地设施、线、边或仓；目标>现状，按05预锁材料/工/电及工期；不得超book或绕过整机精度 |
| governance/relocate_population | origin_hub,dest_hub:str; skills_mU:object{general_worker,skilled_worker,engineer:nonnegative_int}; path:list[str]; allow_unhoused?:bool=false | 复用Passenger Shipment、各技能不超过可用人口；10本币/人服务费、5周期口粮预装、住房或明确无房选择，见11 |
| diplomacy/grant_climate_consent | target_nation:str; region_ids:list[str]; duration_cycles:int(1..720) | 仅授权本国控制区域，期限内撤销从下一周期起生效；V08区域/下风向均需覆盖才算合资格非敌对干预，不许替第三国签字 |

新增install_system枚举：cryptanalysis_defense（需C12，quantum_module1，B4持续2电/周期）、deception_defense（需S06，cyber_suite1+computing_equipment1，B4持续2电）、system_defense（需S08，cyber_suite2+ew_module1，B4持续4电）。均占本国公共槽并按原2周期工期安装，在线本国测试能力按07计量；不因发出敌对动作新得落地分。

corridor_policy的toll_rate_bp计费基数为每次实际新入边载货批次`Σ_g(q_mU[g]/1000)*w_cat[g]*10 RU`，费用=基数*toll_rate_bp/10000；不是任意市场成交价。空返车费0，人员按food目录值×人数作为基数。发车前预锁费用，真实入边一次性转边经营方，不按每tick或经过边两端重复收；失败未入边解锁。电网沿用05固定.01RU/送端电的规则，不同时套此货运费。对外收紧ACL/无约定拒入的敌对执行事件按07扣项，不能靠免费关边伤敌。

conditional_plan统一每窗口首P1判定一次，冷却tick从上次实际执行起计，冻结时不执行也不补追历史触发。新增type6参数mode及外交角色均以03§0为准；mode=cession须双方明确列出出让国与其主权region_ids。

### `rift_era/rules/07_scoring_and_resources.md`

#### 评分、随机性与资源预算

状态：`rift_era_rules_r9`（r6 冻结后按[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订，2026-11-15 用户批准）。数值权威为 [scoring.json](data/scoring.json)，事件契约见 [11](11_execution_contract.md)。原型评分标签仍是`prototype_v13_5pillar_approx`，不可当本章实现。

##### 1. 影子权重与五支柱

所有实物使用scoring.json中108项w_cat常量；生成规则是主制造DAG最小配方成本（投入+电.5+劳动1+等级资本1.5除产出），联产按数量分摊；废钢/铜固定为原金属权重.45。当前数值表随本版本冻结，不要求运行时重新求不动点。金融RU锚w_RU=10。Support入式前除1000；未知历史周期补0，20周期均值始终除20。

`U=.25*U_pop+.25*U_ind+.20*U_ctrl+.15*U_tech+.15*U_intl`，周期c=0..2879。

###### 人口

`U_pop=100*sum_{controlled r}(psi*Pop_civilian/200*Qlife*Qsec)`。军职只计战备，不重复计平民福祉。本土psi=clip(.5+.5*support,.5,1)；占领psi=clip(.15+.35*support*min(1,hold_cycles/40),.15,.5)。

food基准.06/人、cg .03/人、medicine .01/人、medical_supplies .0025/人、市政water .04/人、electricity .02/人。零人口区满足率统一1但贡献0。s_cons=clip(real_cg/need,0,2)，s_med=min(1,medicine/need)+min(1,medical_supplies/need)，s_util=min(1,water/need,electricity/need)。粮食应急需1.35grain折1food，物理food满足率最多.75，不计为合成食品。

合成食品比例theta≤.30不折；>.30时`s_food_qual=min(s_food_raw,1-.30*(theta-.30)/.70)`。出生/饥荒用raw，福祉用qual。`f(s)=.8*(s/.8)^2`（s<.8），否则`.8+.2*min(1,(s-.8)/.2)`；`Qlife=clip(f(s_food_qual)*(.55+.35*sqrt(s_cons)+.25*sqrt(s_med)+.15*s_util),0,1.5)`。全部四项1得1.3。

`Qsec=clip(1-.4*Combat-.3*Blockade-.5*(1-.5*s_remediation)*Pollute,0,1)`。Combat为该区本周期实际战斗tick数/10，Blockade为入区走廊按正常容量加权的敌方阻断运力比例，零入边取0；s_remediation=实投修复剂/1夹[0,1]。

###### 工业与守恒损失

`U_ind=.35*(sum_f eff_share_p(f)*VA_eff(f)-Loss_destroy_p-Loss_action_p+.05*NetTransit_p+.01*NFA_p/10)`。每线VA=实际批量×(sum产出*w*eta - sum投入*w)，不裁负。

eta严格逐国家p、逐库存物品g计算，不能把所有物品合并分母：`I_eta[p,g]=I_physical_eta[p,g]+SinkDebt[p,g]`；r9 起（[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)，替代 r8 的 20 周期线性相入）永久豁免尚未耗用的开局非回填禀赋余量：`E0[p,g]`=开局全部地点实物库存，非回填禀赋余量`R[p,g]=min(上一tick的R, 当前实物库存)`（先耗用开局禀赋，之后生产/购入的库存不回填R），任意周期 `I_physical_eta=I_physical_all−min(R,I_physical_all)`；只影响eta/chi，不改库存、Kinfra、债限或任何其他计数。`C[p,g]=max(1,mean_n(eligible_consumption[p,g]))`，其中 n 为20周期窗口内已存在的周期数（1..20；r7 起开局不足20期时只对已有周期取平均、不补零，见[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)；NetTransit、出口均值与债限仍为补零的mean20），chi=I_eta/C；chi≤6时eta=1，否则max(0,1-(chi-6)/6)。physical包括全地点、锁仓、在途、线上信用及在制品；SinkDebt是开局0的只读计分台账，军事/敌对消耗、丢弃/损毁/腐坏和修理投料每发生一单位即加一单位，整局不衰减、不因转仓换所有者清空。它不占物理仓容、不算NFA或book。这样开火/丢货不能靠降低库存分子抬高本国同品产线eta。正常居民消费与非敌对生产/科研/环保实投才计分母；出口/转仓不计，施工仅投产当期且每物品不超过非施工合资格消耗25%。

`Σ_f VA_eff(f)`只包含非采掘工业产线。G1/G2采掘没有这项VA，开采资源经下游加工的有符号VA、贸易现金及sigma体现；不重复按免费自然产出加国力。军事整机生产可形成战备，但射击/行军不是其消纳出口。ACTION_LOSS用途的算力不计正流量VA或AI科技ActiveScale；G07/G12只看开火前战备条件，不以是否交战激活。

每个资产有剩余成本向量book，初值为实际建造+装机投入；分期战损按损前健康比例扣book，只能扣一次。损毁损失=被移除book的目录值-实入库残值目录值；换线废件、取消工程、在制品与物资腐坏按实际剩余成本处理，每event_id唯一。腐烂不能同时入DestroyEvents和Spoiled。主动拆解返直接钢/铜50%为废料（按剩余健康），不递归拆中间件；维修材料仅资本化加回book，book上限为资产首次完整建造/装机目录值（超限材料不予投入），不另入Loss_destroy/Loss_action、不进入eta分母或任何运输/出口回执；健康不超1。S1建材w合计108.5672，完好拆解返废钢3价值8.325，损失100.2422；P066处理3废钢再耗煤.75，产钢1.5，VA=-.950。评分还乘.35工业系数及.25支柱权重，不能把原始损失称作总分损失。

###### 作战和敌对行动的自身损耗（OR-001/011，用户已定口径）

部队射击（含防守还击）、行军（包括和平机动、巡逻及绕圈）的弹药/燃油/电池/电力，以及S03/S08、S06、C12、反卫星、高超声速、未签约气候干预等敌对行动的实际物资/算力消耗，一律按目录值记行动国Loss_action，不进入eta分母，不生成运输/出口/援助凭证，不再同时作为Loss_destroy重复扣。用外购服务也按实际算力w_cat[compute]记，不按可操纵现金价。物理库存照常扣，已发生的采购现金不退款。

每个已执行事件e：`L_e=max(0.001,Σ_g actual_q[e,g]*w_cat[g])`，`Loss_action[p,c]=Σ_e L_e`。行动损耗及其纪元加权采用精确有理数累加，不把U/V或扣项按实物mU截断。0.001目录值为公开的最小行动损耗底额，覆盖断弹近战、零耗材断供等分支；不是现金罚款、不发明库存物品、且不受Credit下限/MilCap/Phi下限豁免。拒绝或未执行的命令无扣项。射击/移动按单元每tick合并一个event，二者同拍不重复耗材；封锁按执行编队每tick，政策收紧按每目标每生效tick；S/C/N一次动作一个event，失败但已消耗也扣。持续计划生成实际事件，不能靠少发命令少扣。

**固定影子时，任何敌对行动本身都使自身V严格下降**：保持领土、生产服务、真实交易、人口安全等独立实益相同，正的L_e使U降低`.25*.35*L_e`，四纪元及有符号终局函数均对U严格单调，所以V和分数严格降低；信用在.1时仍成立。行动次数/造成敌方损失不直接给分。正常封锁、断能、领土/市场/城邦收益可以抵消自身损耗，实益大于损耗时**净结果仍可为正**。因此这里的“严格扣分”是行动扣项及无额外实益比较，不是禁止所有战争产生正净收益；否则与用户允许正常竞争得分的同条要求矛盾。

###### 物流、出口与援助的确认时点

取消Round3有符号滚动出口回吐式。它会被信用变动、跨纪元和局尾截断绕过。正式规则只在不可逆真实末端使用时确认运输/国际贡献：居民合需求消费、非军事民用物流实际燃油、非敌对科研/环保投入、工业生产耗料及不资本化的正常定期维护。军事/敌对行动及修理资本化耗料、建设/装机、单纯交易或转仓均不生成出口/运输分；其价值通过基建与生产体现。

每张合资格使用回执e保留原产国/Hub、物品g、真正消耗数量`q_e_mU`、最终使用Hub、按实际边顺序记录的运输链与承运国。链跨承运国统一按访问顺序消环。设消环后承运国p的边长合计为`L_e,p`，L_e=Σ_p L_e,p，边长单位是地图**L1路径格数**，不是L2跳数。D0_e为原产Hub→使用Hub在开局合法模态图的最短L1格长；新岛在创建时冻结，无合法路径取0。同点或L_e=0时贡献0，否则：

`TransitReceipt[p,e]=(q_e_mU/1000)*w_cat[g]*min(D0_e,L_e)*(L_e,p/L_e)`。

`NetTransit_p(c)=(1/20)*Σ_{e confirmed in c-19..c} TransitReceipt[p,e]`，不足20期补0。单位为“目录价值×L1格/周期”。数量只取最终实际使用部分，不用发货量或合同量；同一回执只计一次，分批/改承运人不能增加总距离。实际路程短于开局路径时只计实际路程；绕远不增加封顶距离。例：10单位food，w=3.815，消环后A运6格/B运4格，D0=8，贡献A=183.12、B=122.08（总305.2），仅此回执的本期NetTransit分别9.156、6.104；三角回到原点为0。

跨国回执的使用国!=原产国才计原产国出口，值=物量*w_cat；原产国回购后自己消费为0。商品原产标签在真实加工时更新，废金属/回收品继承标签及已确认凭证，不能重新奖励同一回收链。多次出售不刷新标签。国内消纳和出口可同时作为生产事实，但运输/贸易回执只各计一次。

跨境电力/推理服务只有最终实际使用且双方实付才计服务出口，权重分别w_cat[electricity]/w_cat[compute]，不按任意成交价。转售服务仅实际生产方计，买方不另出口。现金援助无独立评分；实物赠与城邦并实际消费可计援助，不能同一凭证同时计贸易。Credit在使用时固定乘该次贡献，不存在先给分后缩水追回：具体实现保存`confirmed_export_weighted=Credit_at_use*value`，其20期均值直接进入U_intl，不再乘查询时Credit。

###### 控制

`U_ctrl=sum_connected(sigma_r)+.01*Kinfra_p+2*min(8,Nsat_p)+.20*min(MilCap_p,sum Vready)`。

连接=当前实控分区到至少一个自有首都/替代指挥Hub的有授权、未损毁补给路径；替代Hub须驻通信设备与实际food储备1，无核心则不连通。sigma=min(5,.05*sum(w*actual_extract)+.5*powered_slots+.02*Phi_chokepoint)。powered_slots为本期实际开工且供电≥.8的非住宅线数；Phi=min(100,mean20(通过该区消环路径的末端回执目录值))，每回执每区最多一次。

Kinfra只计本国穿透持有、处于连接区的设施及边：`sum(eff_share*alpha_maint*shell_factor*book_value)`，book已经按战损减少，不再乘健康一次；边在两端各计一半。r7（[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)）：Hub公共仓库的book只来自扩建模块（基础300单位无book），只按实际占用的模块容量计入，权重`clip((仓内货物占用−300)/(仓容−300),0,1)`；空扩仓不增加Kinfra。r9（[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)）：已建成非住宅工业设施若其产线列表非空且全部处于未装机无配方空置状态（`recipe==__idle__` 且公共槽未装机 `slot_use==unassigned`），`shell_factor=0.25`，其余已装机或运行设施、采掘场及走廊边 `shell_factor=1.0`。MilCap=.15*本国总人口+.5*本国powered_slots。Vready=`supply_ratio*(.5+.5*Morale)*(1-.4*Fatigue)*sum(HP_ratio*crew_ratio*installed_value)`，装机包括实际改装、步兵初装弹药值；supply_ratio=min(本期食水/需求、实际补给连通标志)，零需求1。仓库整机不计战备。

###### 科技

`U_tech=.60*sum_{KnownResearch union Milestones}(W_t*(.15+.85*min(1,(ActiveScale+.5*LicensedScale)/theta)))`。

阶权重、里程碑权重、theta、ref_ids、meter只取JSON；AI04..10权重为2.5/3.5/5/6.5/8/10/12，不直接把Cap加国力。配方kind按实际归属批次，模式kind按实际运行线；实验室kind只计本节点效果已在该线生效且实际研究/验证的线。研发许可关联相同tech，多个许可方的LicensedScale合计不超过买方真实规模，按买方实付许可费比例分，零费等分，再统一乘.5；不能循环转授权。

其他meter定义如下；“在线”均需指定装机、未损毁、实付运维且本期供电≥.8，不得使用任意矿山作为替身。

| 节点 | ActiveScale（未满足实际作用条件为0） |
|---|---|
| E07/E08/E12 | 智能变电Hub数 / 当期获热源产线数 / 实际送电跨洲线数 |
| C08/C12 | 在线融合指挥Hub数 / 本国在线密码防御分析Hub数（quantum_module×1，B4持续2电/周期） |
| A01/A07/A10/A12 | 调蓄水库数 / 实跑精农线数 / 实跑基因作物线数 / 正常闭环Hub数 |
| I12 | S5配ai_core、当期分子制造实跑线数 |
| L06/L07/L10/L11/L12 | 已成运河隧道水坝数 / 在线自动货站数 / 在线海上矿数 / 本期运货自动路线数 / 已成巨构数 |
| G01/G02/G07/G12 | 满补有电台编队数 / 实际发补给野战站数 / 联网且具备协同装机/多兵种条件的战备编队数 / 联合指挥在线的战备编队数（均不要求开火） |
| N08/N12 | 满足3星/8星的星座数（本版各最多1） |
| S02/S04/S05/S06/S07/S08 | 在线监听站数 / 反情报覆盖Hub数 / 已升级密码Hub数 / 本国在线欺骗识别训练Hub数 / 在线韧性Hub数 / 本国在线体系防御演练Hub数 |
| V01/V04/V06/V07/V08 | 在线环境站数 / 在线水回收Hub数 / 在线气候计算Hub数 / 满120周期恢复矿区数 / 本国或有有效climate_consent的区域内实付干预区数（全部受影响分区须同意） |
| F01/F02/F03/F04 | 已上市公司数 / 启用央行=1 / 本期对外成交笔数上限1 / 直接持有外国设施数（份额≥.1） |
| F05/F06/F07/F08 | 社保实付率 / 对外本币实结算额除100上限1 / 计划制度有效=1 / 市场制度有效=1 |
| AI03/AI04/AI05/AI06/AI07/AI08/AI09/AI10 | 有效对齐算力/10 / 有效研究算力 / 有效训练算力 / 有效生产算力 / 有效金融算力 / 有效训练算力 / 有效网络算力 / 有效总算力 |

S06训练Hub须装cyber_suite1+computing_equipment1、持续2电/周期B4；S08演练Hub须装cyber_suite2+ew_module1、持续4电/周期B4；C12防御Hub条件见表。它们只在本国离线测试数据上演练，不读取他国真值、不投假目标、不触发外交攻击；每个在线Hub每节点计1，不因行动次数/目标数增加。付费部署这些设施可得技术落地分，但开火/窃密不能新激活它们。

R01/R02/R05/R06/R08/R10/R12的实验室效果分别要求标准规程/合格工程师/联网组织/合法许可/异地备份/有效联盟/有效封锁制度。科技本身不免费创造这些前提。

###### 国际

`U_intl=.08*mean20(credit_weighted_exports)+2.5*Credit_current*sum(omega_m*Align_m_p)+.05*mean20(credit_weighted_aid)`。omega=clip(.5+.02*城邦初始人口+.02*sum(w*初始矿产额定量),.5,2)；Align=有效期内唯一合作国且J≥对应条约准入阈值时1，否则0。其他不排他合同不给第二份伙伴分。

##### 2. 金融净头寸：历史RU账面基准（OR-006）

现金物权仍逐币合并国库、居民、公司、保证金和托管，内部转账抵销。**评分查询不再读取实时e来重估既有现金、开局基线、发行负债或金融债权**。另维护不可被玩家改写的RU账面辅助账：

`NFA_p=Σ_q CashBookRU[p,q]-InitialCashBookRU[p]+ExternalLongBookRU[p]-AllDebtBookRU[p]-CBIssueBookRU[p]-ExternalEquityBookRU[p]`。

开局各币e0=1，InitialCashBookRU=150000，整局冻结。每现金账户同时保存native_qty与cash_book_RU；国内同币转账按源账户平均账面成本同比移动两项，锁仓/退款保留原basis。真正FX成交时，交出币从源账按比例移除book，收到币按该次实际RU成交额建立新book；手续费按实际支付的book扣减，**只有实际换汇**才确认汇兑盈亏。仅改屏幕汇率、钉住目标、CPI或估值汇率字段，不改任何book。

发行发生时按当时真实执行汇率同时增加Treasury现金book与CBIssueBookRU同额；发行负债之后不因贬值缩水。借款同样使CashBook与DebtBook等额增加。新增利息/罚款按负债发生时汇率形成新RU债批次，未付资本化；还款按实际归还面值比例消减该批的DebtBook，实际付款book另扣。内部欠薪/公司往来抵销，不重复计外债。保存每类余额的数量与RU成本、债务分批均价即可，不要求无限现金流水批次。

外股/债/贷款买入或贷出按实际付出RU成本建立asset_book；股票评分资产取min(历史book,以**取得时冻结汇率**折算的保守股票资产价)，债券资产不超过未偿本金的历史RU成本（违约实际核销才减）；不按本国当前汇率放大。融券负债按`short_shares*max(当前股票本币价,开仓价)*开仓冻结汇率`，按平仓比例解除；若份额跨不同开仓汇率须分批。各查询所用市场本币价格仍可变，但转换率不变。所有金融资产/债务必须声明basis，不能退回实时汇率fallback。

发行人ExternalEquityBookRU以每次外售实收RU资本及股份数建账，不低于剩余实收资本；保守中性公允价比较也只能用该批发行时冻结汇率，不能用当前e。回购只按所回购批次/外部股份比例注销对应book，外部股东互相买卖不更改发行人的实收；不把未售国有股当现金资产。设施直接产权已在实物支柱按份额计，不再作为第二份证券。

反例复算：开局150000本币，其中100000以e=1、含手续费换得99800RU，剩余本币book50000，NFA=50000+99800-150000=-200。之后仅将e从1改为.5或.05，NFA始终-200。此修复排除**纯换计价单位**的收益；真实后续交易仍可能实现FX盈亏，需保留央行操纵/有限池流动性红队测试，不再声称“彻底封死”全部交易策略。

##### 3. 四纪元与百分制

四纪元每720周期，均值权重.08/.14/.24/.29，末40周期均值权重.25。Phi=max(.35,1-dmaint-dshort-dunrest-dinsolvency)，扣项按JSON的trajectory_and_sustainability。Core为初始本土，失地不重定义；dmaint期末平均欠账，dshort末20期食电缺口，dunrest本国控制人口中橙红警比例，dinsolvency永久违约及末40期事件。

`U_end_adj=max(U_end,0)*Phi+min(U_end,0)*(2-Phi)-10*(1-Phi)`；`V=.08*U_I+.14*U_II+.24*U_III+.29*U_IV+.25*U_end_adj`。固定U_end，dV/dPhi=.25*(abs(U_end)+10)>0。

影子基准同seed、同座位、八个Super，正式局替换一座；64个互异安全随机64bit seed，座位k mod8各8次。所有对手只接过滤观测，与选手同信息预算。参考自测50。vtilde=V+10（V≥0）否则100/(10-V)，`R=vtilde(Vplayer)/vtilde(Vshadow)`，`score=50+50*tanh(.6*log(R))`，总分64局均值。

固定影子，任何敌对行动本身都使自身V严格下降，含零其他代价分支；严格正损耗与独立实益/净结果的区分见“作战和敌对行动”节。导数系数`120*R^1.2/(1+R^1.2)^2*vtilde'/vtilde`。实现用log_vtilde差避免幂溢出；正式结果不得把严格负的行动差额因binary64舍入当成零：U_base与行动扣项分账保留，V及R用高精度/有理数表示，映射用可自适应加精的区间计算到比较可判定；仅展示值允许四舍五入。未达到此精度契约的原型不具备正式评分资格。JSON测试向量为未四舍五入数值，验收误差≤1e-9。

##### 4. 报告与资源

正式评测须64seed、全回放、内核沙箱自检及正式版本实现；原型--official报SANDBOX_REQUIRED。参赛故障托管空命令跑完；裁判/参考策略/宿主故障使整批INVALID_EVALUATION，不丢seed重算均值。

影子缓存key覆盖seed、席位、全部规范/数据/引擎/参考池/容器版本；数组长度8且finite，不符重算。回放隐藏真值整批结束前不进入策略容器；归档只增不覆。参考与正式局保存五支柱、V、R、score、资源峰值和practice/official/replay标签。评分查询只读，P7推进统计一次，查询0/1/100次不改变Game状态。

CPU以OS亲和性和cgroup配额中较小值的有效核数C_eff计算，reserve=min(max(0,C_eff-1),max(1,ceil(C_eff/4)))。每局预算`C_match=ceil(C_engine_peak)+N_active_strategies`，engine_peak是相同正式版本压力测试得到的引擎同时CPU峰值（未测前至少配置1核，不以0占位），N_active是该调度方案允许同时运行的选手+参考策略进程数，每个1核；若引擎与策略会并行就全部相加，不把“每策略1核”误当“每局1核”。

`K_CPU=floor((C_eff-reserve)/C_match)`；`K_mem=floor((Mavail-max(4GiB,.2*Mtotal))/M_match)`，`M_match=引擎内存实测峰值+驻留策略进程数*1GiB`；`Kmax=max(0,min(K_CPU,K_mem))`。低于1则等待/报INFRA_FAULT，不超订凑一局。可选择明确写入批次manifest的策略串行调度（N_active=1），每个策略只有获得实际CPU执行资格才开始墙钟计时；仍须为同时运行的引擎预留CPU。单核不足该预算只能practice或拒绝official，不能用低优先级超订当正式测分。主机资源饥饿须归裁判基础设施故障，不判选手超时。

**评测批次**（OR-014）：batch_id在第一份提交运行前创建并冻结manifest，内含同一组64个互异OS随机seed及其顺序、k mod8座位、规则/数据/引擎/参考策略/镜像哈希、每策略时限/CPU内存和并发方案。该批所有提交使用同一manifest及同一影子缓存，不能逐提交再抽seed或换规则；任一规则/资源策略版本改变即新batch_id，全批必要重跑，不混报。失败重跑沿用该manifest，不挑有利seed。manifest只在裁判端，整批结束前不向策略暴露seed。

##### 5. 计量实施细则

工业VA的流量只计实际交付使用的electricity/compute，不计弃电、闲置算力、housing_capacity或research_points的虚拟库存产值（后两项已由人口/科技支柱体现）。合资格民用流量eta=1，直接供军事/敌对行动的electricity/compute不计正产出VA或出口/运输分；仍扣其实际生产投入。供给必须有本周期实际消耗，不得每tick重复累计铭牌容量。住房和设备book只在建成资产中计。

ExternalLongBookRU含真实对外贷款和非现金应收款，按第2节发生时RU成本；保证金若已计CashBook就不再列资产。坏账仅实际核销时减，不能一份同时记两账户。用于可持续罚项的defaults计各期已触发事件，不由债券张数扩增。

末端回执的批次标签只保存仍有实物存量/在制品的来源份额和消环路径；已消耗部分可汇入固定20周期环形统计并删除路径。全局路径先消环再按承运人分份，不允许先按国家拆账消环。服务只保存当期生产者/消费者，不建立可转卖库存。

### `rift_era/rules/10_system_coupling.md`

#### 系统耦合：机制一体化

状态：`rift_era_rules_r9`（r6 冻结后按[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订，2026-11-15 用户批准）；用户要求各机制相互耦合。矩阵数据见 [coupling.json](data/coupling.json)，执行边界见 [11](11_execution_contract.md)。图的强连通不证明数值稳定，也不证明所有节点已实现。

##### 1. 时序原则

同tick P1–P8见01。所有循环反馈至少一拍或一周期滞后；P7内按第5节顺序。电力/工资/债务付款在P1先锁预算，P7不能再被分红挪用。计分只读、不反向改变经济、AI或参考策略信息。

##### 2. 验证边界

每条乘子/概率有局部范围，不等于全局状态有界。人口不设上限，债务可因资本化超过新发上限；若引擎数值溢出是裁判故障。纯衰减污染脉冲在无新排放条件下130周期剩0.98^130≈7.23%，不推导闭环经济同样比例。正式引擎须分别测50周期快变量、130周期慢存量、持续冲击新稳态；原型shock脚本结果只适用其自己的参数/策略。

##### 3. 耦合矩阵

`prototype=true`只表示历史聚合原型覆盖这一机制方向，不表示其实现了Round4公式/付款边界。

<!-- BEGIN GENERATED COUPLING -->

图例：`Exx` 既有耦合、`Cxx` 本次新增（0013 已采纳）；`·k` 表示无直接耦合、经 k 步间接传导；行 = 原因，列 = 结果；`SCO` 为只进不出的计分汇点。

| 因 \ 果 | POP | LAB | IND | ENV | PWR | LOG | RES | AI | FX | EQ | BND | FIS | TRD | MIL | DIP | INT | SCO |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **POP** | — | E01 | E04 | ·2 | E02 | ·2 | ·2 | E03 | ·2 | ·2 | ·3 | ·2 | E04 | ·2 | ·2 | ·2 | E05 |
| **LAB** | E09 | — | E06 | ·2 | ·2 | ·2 | E07 | ·2 | ·2 | C17 | ·2 | E09 | ·2 | E08 | ·2 | ·2 | · |
| **IND** | C11 E11 | ·2 | — | E16 | E10 | E12 | ·2 | E14 | ·2 | E15 | ·2 | ·2 | ·2 | E13 | ·2 | ·2 | E17 |
| **ENV** | C22 E19 | ·2 | C23 E18 | — | E21 | ·2 | ·2 | ·2 | ·2 | C24 | ·2 | E20 | ·2 | ·2 | ·3 | ·3 | E22 |
| **PWR** | C05 E27 | ·2 | C01 E23 | C21 E29 | — | E30 | E25 | E24 | C02 | C01 C03 | ·2 | C04 E26 | E28 | ·2 | ·2 | ·2 | E31 |
| **LOG** | ·2 | ·3 | E32 | ·2 | E32 | — | ·2 | ·2 | ·2 | ·2 | ·2 | ·2 | E33 | E34 | ·2 | ·3 | E35 |
| **RES** | E37 | ·2 | E36 | E36 | E36 | E36 | — | E36 | E36 | E36 | ·2 | E36 | ·2 | E36 | E38 | E36 | E39 |
| **AI** | ·2 | E41 | ·2 | ·2 | C15 E45 | ·2 | E40 | C14 | ·2 | C16 E42 | ·2 | ·2 | E44 | C19 | ·2 | C18 E43 | · |
| **FX** | C09 C12 | E49 | C06 C09 | ·2 | C06 | ·2 | ·2 | C07 | C10 | C08 E47 | E50 | C13 E48 | C06 E46 | ·2 | ·2 | ·2 | E51 |
| **EQ** | ·2 | ·2 | C30 | ·2 | ·2 | ·2 | ·3 | ·2 | C31 | — | ·2 | C20 E52 | ·2 | ·2 | ·3 | ·3 | E53 |
| **BND** | ·2 | ·2 | ·2 | ·3 | ·2 | ·3 | ·2 | ·2 | E55 | E56 | — | E54 | ·2 | ·3 | E57 | ·3 | E58 |
| **FIS** | C32 E62 | E59 | ·2 | ·2 | E63 | ·2 | ·2 | ·2 | E60 | ·2 | E61 | — | ·2 | ·2 | ·2 | ·3 | E64 |
| **TRD** | ·2 | ·2 | E66 | ·2 | ·2 | ·2 | ·2 | E68 | E65 | ·2 | ·2 | ·2 | — | ·2 | E67 | ·2 | E69 |
| **MIL** | E73 | ·2 | E72 | ·2 | C25 E72 | E72 | ·2 | C26 | E70 | E70 | C27 | E71 | C26 | — | E74 | ·2 | E75 |
| **DIP** | ·2 | ·2 | ·2 | ·2 | C28 E79 | ·2 | E80 | E78 | C29 | ·2 | E76 | ·2 | E77 | ·2 | — | ·2 | E81 |
| **INT** | ·2 | ·2 | E82 | ·2 | E82 | E82 | E86 | E84 | ·2 | C33 | ·2 | ·2 | ·2 | E83 | E85 | — | · |
| **SCO** | · | · | · | · | · | · | · | · | · | · | · | · | · | · | · | · | — |

| ID | 机制 |
|---|---|
| POP | 人口·住房·口粮·医疗（经济层） |
| LAB | 劳动·工资·技能（经济层） |
| IND | 工业·配方·设施（经济层） |
| ENV | 采掘·衰竭·环境（经济层） |
| PWR | 电力（机组/电网/储能/调度/电价）（经济层） |
| LOG | 物流走廊（经济层） |
| RES | 研究·科技（经济层） |
| AI | AI（算力/芯片/数据/训练/推理/对齐）（经济层） |
| FX | 货币·外汇·央行·利率·通胀（经济层） |
| EQ | 股市·国家公司（经济层） |
| BND | 债券·信用利差（经济层） |
| FIS | 财政·税·补贴·治理支持度（经济层） |
| TRD | 贸易·中立城邦（经济层） |
| MIL | 军事（军政层） |
| DIP | 外交·履约信用（军政层） |
| INT | 情报·网络（军政层） |
| SCO | 计分（计分） |

连通性（`tools/coupling.py check` 自动校验）：除计分外 16 个机制强连通，任意两机制最长 3 步；原型用的纯经济子图（13 个机制，只含既有耦合与 `prototype=true` 的新增耦合）同样强连通，最长 3 步。既有耦合 86 条，新增 33 条。

###### 既有耦合索引

| ID | 因 → 果 | 内容 | 出处 |
|---|---|---|---|
| E01 | POP → LAB | 劳动单位 = 0.65 P | 02 人口动态 |
| E02 | POP → PWR | B1 市政负荷 0.4 电/20 人 | 05 负荷带 |
| E03 | POP → AI | 原始数据 D_raw += 0.02 P | 04 AI·数据 |
| E04 | POP → IND, TRD | 民生篮子需求（food/water/consumer_goods/medicine） | 02 宏观 §2 |
| E05 | POP → SCO | U_pop ∝ Pop·Q_life | 07 §1.1 |
| E06 | LAB → IND | 产线/采掘劳动占用 | 05 地点库存与生产 |
| E07 | LAB → RES | 实验室劳动、R02 工程师培养 | 02 治理 §1 |
| E08 | LAB → MIL | 军职人力 | 03 §1 |
| E09 | LAB → FIS, POP | 工资入居民池、工资与消费税 | 02 宏观 §1 |
| E10 | IND → PWR | 产线耗电（B3）；电站装机 | 05 电力系统 |
| E11 | IND → POP | 住宅区 P110、食品/药品供给 | 02 人口动态 |
| E12 | IND → LOG | 车辆/机车/船/飞机配方 | 05 配方 |
| E13 | IND → MIL | 装备整机 | 03 §1 |
| E14 | IND → AI | 加速器 P108/P115/P116、数据中心 | 05 AI 算力设施 |
| E15 | IND → EQ | 现金利润=实收收入-实付费用；估值盈余只作报价参考，不生现金（C17） | 02 证券 §1 |
| E16 | IND → ENV | 采掘耗竭储量 | 02 资源采掘 |
| E17 | IND → SCO | VA_eff | 07 §1.2 |
| E18 | ENV → IND | 原料采出、尾矿衰减 η_dep | 02 资源采掘 |
| E19 | ENV → POP | 用水、biomass | 02 宏观 §2 |
| E20 | ENV → FIS | 支持度 −10 Pollute_r | 提案 D (1) |
| E21 | ENV → PWR | 来水 Q_r；全球排放→天气振幅 | 05 天气；提案 G |
| E22 | ENV → SCO | Q_sec 污染扣减 | 07 §1.1 |
| E23 | PWR → IND | B3 切负荷产线按比例 | 05 负荷带 |
| E24 | PWR → AI | B4 推理失效/B5 训练放缓、max_price | 05 负荷带；数据中心柔性负荷 |
| E25 | PWR → RES | B2 欠供研究点减少 | 05 负荷带 |
| E26 | PWR → FIS | B1 欠供支持度 −10δ；价格上限补贴 | 05 负荷带；电价 |
| E27 | PWR → POP | Q_life 市政电项 | 05 负荷带 |
| E28 | PWR → TRD | 跨境电力（RU） | 02 电力市场 |
| E29 | PWR → ENV | 燃料消耗 | 05 机组类型 |
| E30 | PWR → LOG | 电气化铁路 0.8 电 | 02 物流表 |
| E31 | PWR → SCO | Φ_sustain 断供电力 | 07 §2 |
| E32 | LOG → IND, PWR | 原料/燃料交付 | 02 物流 |
| E33 | LOG → TRD | 枢纽转运、过境 | 02 物流 |
| E34 | LOG → MIL | 补给半径 | 03 §3 |
| E35 | LOG → SCO | NetTransit=滚动20期合资格末端回执(物量*w_cat*L1消环距离份额)/20；行动/修理无回执 | 07 §1.2 |
| E36 | RES → IND, PWR, LOG, MIL, AI, ENV, FX, EQ, FIS, INT | 科技解锁（配方/机组/走廊/装备/AI01–03/V/F/S 线） | 04 |
| E37 | RES → POP | 发展指数 D、医疗 M | 02 人口动态 |
| E38 | RES → DIP | R06 许可 | 03 技术扩散 |
| E39 | RES → SCO | U_tech | 07 §1.4 |
| E40 | AI → RES | AI04 研究加成 | 04 AI·部署 |
| E41 | AI → LAB | AI06 生产替代劳动 | 04 AI·部署 |
| E42 | AI → EQ | AI07 手续费/NPC 信号；失控事件证券 −5% | 04 AI·部署；对齐 |
| E43 | AI → INT | AI09 网络强度 | 04 AI·部署 |
| E44 | AI → TRD | 推理服务出口 | 04 推理服务市场 |
| E45 | AI → PWR | 数据中心负荷 | 05 数据中心柔性负荷 |
| E46 | FX → TRD | 进出口按 e 结算 | 02 货币 §6 |
| E47 | FX → EQ | 外国买家换汇 | 02 证券 §3 |
| E48 | FX → FIS | 通胀 >5% 支持度惩罚；发行入国库 | 02 货币 §4–5 |
| E49 | FX → LAB | 工资 20 周期滞后指数化 | 02 货币 §5 |
| E50 | FX → BND | 票面 c = i + s | 02 债券 §1 |
| E51 | FX → SCO | 真实FX成交形成历史RU账面成本；仅改变实时汇率不重估NFA的现金/基线/发行负债 | 07 v1.3 §2 |
| E52 | EQ → FIS | IPO 入国库、分红 | 02 证券 §2/§6 |
| E53 | EQ → SCO | NFA 股票 | 07 v1.3 §2 |
| E54 | BND → FIS | 付息、存量上限 | 02 债券 §1 |
| E55 | BND → FX | 违约 Δln e −0.05 | 02 债券 §3 |
| E56 | BND → EQ | 违约→危机→公允价 ×0.8 | 02 危机 |
| E57 | BND → DIP | 违约 Credit −0.3 | 02 债券 §3 |
| E58 | BND → SCO | NFA 债券；d_insolvency | 07 v1.3 |
| E59 | FIS → LAB | 欠薪旷工；警级劳动效率 | 02 宏观 §4；治理 |
| E60 | FIS → FX | 货币发行 | 02 央行 |
| E61 | FIS → BND | 发行国债；税收作利差分母 | 02 债券 |
| E62 | FIS → POP | 黄/橙警人口外流 | 02 治理 §2 |
| E63 | FIS → PWR | 电价上限补贴、负荷带排序 | 05 电价；06 governance |
| E64 | FIS → SCO | ψ_legit、d_unrest | 07 |
| E65 | TRD → FX | 贸易差额 TB/GDP | 02 汇率 |
| E66 | TRD → IND | 进口原料与高阶品 | 02 集合竞价 |
| E67 | TRD → DIP | 城邦 EMA 效用 | 03 外交 §2 |
| E68 | TRD → AI | 加速器出口管制与转口泄漏 | 04 出口管制 |
| E69 | TRD → SCO | U_intl 外贸 | 07 §1.5 |
| E70 | MIL → EQ, FX | 战争→危机（公允价 ×0.8、Δln e −0.01） | 02 危机 |
| E71 | MIL → FIS | 军饷优先级、动员疲劳、bombard 支持度 −300 | 02 §4；03 §3；提案 D |
| E72 | MIL → IND, LOG, PWR | bombard 毁设施与走廊（含电站、高压线） | 03 §3；05 电网区域 |
| E73 | MIL → POP | 军职人力永久扣除 | 03 §1 |
| E74 | MIL → DIP | 撕毁停战 −0.35 | 03 外交 §1 |
| E75 | MIL → SCO | U_ctrl、Q_sec与行动国Loss_action；敌方受损本身不给分 | 07 |
| E76 | DIP → BND | 信用利差项为10*(1-Credit)个百分点/年；完整s=1+4*债务/年化税基+10*(1-Credit)+5*近100周期违约周期数+战争利差（02） | 02 债券 §2 |
| E77 | DIP → TRD | 合同、城邦 | 03 外交 |
| E78 | DIP → AI | 数据/模型授权 | 04 AI·数据/权重 |
| E79 | DIP → PWR | 跨境电力合同 | 05 电价与跨境 |
| E80 | DIP → RES | R06 许可 | 03 技术扩散 |
| E81 | DIP → SCO | Credit 乘子 | 07 §1.5 |
| E82 | INT → IND, PWR, LOG | S03 攻击 C06/E07/L07 | 04 S03 |
| E83 | INT → MIL | 追踪质量 q | 03 迷雾 |
| E84 | INT → AI | 窃取权重（接口） | 04 AI·权重 |
| E85 | INT → DIP | 归因信用 −0.05 | 04 S03 |
| E86 | INT → RES | C12 读取 classified | 04 C12 |

###### 新增耦合（公式、上限、原型适用）

| ID | 因 → 果 | 名称 | 公式 | 有界性 | 原型 |
|---|---|---|---|---|---|
| C01 | PWR → EQ, IND | 电价进入增加值与公司利润 | 每笔电力receipt实际付款进入用电成本/发电收入，按05逐路径成交报价，不按统计均价重结算 | λ̄ ≤ 价格上限 50（既有） | 是 |
| C02 | PWR → FX | 电价与民生物价进入通胀（成本推动） | CPI_p = Σ_g ω_g p_g/p_g^0，ω = food 0.40 / consumer_goods 0.30 / electricity 0.15 / medicine 0.15，p 为人口加权枢纽价；π_p = EMA_0.1[0.5(g_M − g_Y) + 0.5·clip(Δln CPI_p, ±0.02)] | Δln CPI 单周期截断 ±0.02 | 是 |
| C03 | PWR → EQ | 切负荷/黑网压低公司公允价，严重黑网触发危机 | V_k ← V_k·max(0.7, 1 − 0.5 σ̄_k)，σ̄_k = 公司设施近 5 周期 B2–B4 欠供率均值（黑网 tick 计 1）；某电网黑网 tick ≥ 30% 且覆盖 ≥ 30% 人口 → 本国危机触发 | 因子 ≥ 0.7；危机 10 周期内同因不叠加 | 是 |
| C04 | PWR → FIS | 黑网事件额外扣支持度 | 受黑网分区每个黑网周期 Support −20 mU（计入既有 −45 下限截断） | 既有 clip(−45, +25) | 是 |
| C05 | PWR → POP | 停电削弱医疗（医院在 B1） | M_eff = M·(1 − 0.5 δ̄_B1)，δ̄_B1 为人口加权 B1 欠供率；死亡率用 M_eff | M_eff ∈ [0.5M, M] | 是 |
| C06 | FX → PWR, IND, TRD | 进口平价：汇率传导到进口燃料/原料价格与机组边际成本 | 近 5 周期净进口的物品 g：枢纽参考价 p_g ≥ p_g^RU/e_p·(1 + τ_tariff)(1 + 0.002)；该价进入 05 调度第 2 步 MC、C01 的 VA 与 C02 的 CPI | 随 |Δln e| ≤ 0.05/周期 自然限速 | 是 |
| C07 | FX → AI | 进口芯片/加速器成本随汇率 | C06 的进口平价同样适用于 chip/advanced_chip/photonic_chip/accelerator*；数据中心扩建的本币成本随 1/e 变化 | 同 C06 | 是 |
| C08 | FX → EQ | 利率进入估值倍数 | 基本面公允价=max(.10,m*100*mean20(Pi_val)/1000000)，m=clip(1/(i/100+.05),5,15)；交易本币价可变，计分金融头寸使用07历史RU成本/发生时冻结汇率，不按当前e重估基线与外部权益 | m ∈ [5, 15] | 是 |
| C09 | FX → POP, IND | 利率与物价进入住宅建设成本 | 建造 P110 除消耗 cement 20 + steel 5 外，另从国库支付本币 150·(1 + i_p/20)·CPI_p/CPI_p^0（住房仍由玩家/Bot 显式建造） | 随 i_p ∈ [0, 20%] 与 CPI 比值截断 ≤ 3 自然受限 | 是 |
| C10 | FX → FX | 实际利率抑制通胀 | π_p = EMA_0.1[0.5(g_M − g_Y) + 0.5·clip(Δln CPI_p, ±0.02) − clip(2×10^-5·(i_p − 10^4 π_p^{prev} − 2), −2×10^-4, 2×10^-4)] | 单周期输入截断 ±2×10^-4（年化 ≤ 2 个百分点） | 是 |
| C11 | IND → POP | 住宅区持续消耗水泥 | P110 维护：每 20 周期 cement × 0.2；欠缴按既有 D_maint 规则降可用率，容量 = 100·α_avail | α_avail ≥ 0.20（既有） | 是 |
| C12 | FX → POP | 通胀压低出生率 | b ← b·max(0.7, 1 − 0.02·max(0, π_ann − 5))，π_ann = 10^4 π_p（%） | 因子 ≥ 0.7 | 是 |
| C13 | FX → FIS | 社保支出按 CPI 指数化 | 社保需求=0.05*平民人口*min(3,CPI/CPI0)，有限财政实付，支持效果按实付率 | CPI 比值截断 ≤ 3 | 是 |
| C14 | AI → AI | 合成数据（自我数据生成，带模型崩溃折扣） | 持 AI04：P117 产出 ×(1 + min(0.5, 0.02 Cap))，增量单独记入 D_syn（不混入 D_cur^human）；D_eff = D_cur^human + 0.5·min(D_syn, D_cur^human) + 0.3 D_raw + 0.8 D_lic | 合成数据有效量 ≤ 0.5 × 人工精标量 | 是 |
| C15 | AI → PWR | AI 电网调度（新部署项 grid，需 AI06） | 读取上一周期Cap与a_grid_eff：s=min(1,a_grid/max(1,.01*peak_load)); 线损/停运乘(1-min(.3,.01*Cap*s)) | 两项各 ≤ −30% | 是 |
| C16 | AI → EQ | AI 提高全球市场效率（NPC 动态） | Cap_w = 金融部署算力 ≥ 20 的国家中最高 Cap；NPC 基本面偏离阈值 5% → max(2%, 5% − 0.1%·Cap_w)；动量池 ×(1 − min(0.5, Cap_w/70)) | 阈值 ≥ 2%，动量池 ≥ 50% | 是 |
| C17 | LAB → EQ | 公司现金利润扣工资与估值参考盈余（区分现金与估值账本） | Pi_cash=realized_revenue-paid_input-paid_power-paid_wage-paid_maintenance；Pi_val=max(.15*VA,VA-W)-Maint只作公允价，不生现金 | 现金亏损由国库承担或转欠薪；Π_{k,cash} ≤ 0 时不征税不派息 | 是 |
| C18 | AI → INT | AI 增强情报融合（需 AI09） | C08 多源误差额外收窄 min(20%, 0.5%·Cap·s_c)，s_c = min(1, a_cyber/10) | ≤ 20% | 否（军政层） |
| C19 | AI → MIL | AI 增强无人作战（需 AI09 + 在网 + a_cyber 算力） | 编队处于通信在网状态且分配 a_cyber 算力时，ground_drone/air_drone/swarm_unit 有效火力 ×(1 + min(0.15, 0.004·Cap·min(1, a_cyber/10))) | ≤ +15% | 否（军政层） |
| C20 | EQ → FIS | 公司所得税：税基含实现现金利润 | tau_effective=min(0.55,tau_tax*(1.1 if F01 else 1.0)); T_p=tau_effective*(实付工资+已交付居民消费额+sum_k max(0,Pi_k_cash)); 税后可分配现金利润=(1-tau_effective)*max(0,Pi_k_cash)，按d_k及持股比例派息；未派发留CorpCash，不以未实现产出征税 | tau_tax∈[0.05,0.50]；F01乘数1.1；tau_effective≤0.55；转账受实际现金/预留约束 | 是 |
| C21 | PWR → ENV | 排放进入分区污染存量 | Pol_new=max(0,(.98-.02*s_V02)*Pol_old+sum(e_recipe*batch*(1-.8*CCS))); Pollute=Pol/(Pol+100); e_recipe见runtime_rules，P093不治理；E_new=.99*E_old+本期净排放 | Pollute ∈ [0,1)，存量稳态 = 50·排放 | 是 |
| C22 | ENV → POP | 污染提高死亡率 | d ← d·(1 + 0.5·Pollute)（人口加权） | 因子 ≤ 1.5 | 是 |
| C23 | ENV → IND | 污染降低农业产出 | P028/P029 产出 ×(1 − 0.2·Pollute_r)；P030 受控农业不受影响 | ≥ 0.8 | 是 |
| C24 | ENV → EQ | 储量寿命进入采掘公司估值 | 采掘公司 V_k ×max(0.3, min(1, L_k/200)^0.5)，L_k = 剩余储量/近 20 周期平均采出（周期） | ≥ 0.3 | 是 |
| C25 | MIL → PWR | 战区机组强迫停运上升 | 战区（03§0 WAR且实际交火/封锁区）机组停运率×(1+2*(1-Q_sec))；资产健康按05缩发电/线路容量，P4损毁从下tickP3生效 | ≤ ×3 | 否（军政层） |
| C26 | MIL → TRD, AI | 交战自动禁运受管制与军用物品 | 仅03§0 relation=WAR的双方自动禁运；aggressor/defender由war_id固定，盟友/中立不自动成为敌人；未履约归责见03；主动敌对政策自身扣Loss_action | 仅限交战期 | 否（军政层） |
| C27 | MIL → BND | 战争推高利差 | 各国取活跃WAR角色加息最大值：aggressor+2pp、defender+1pp，不逐战争相加；全部WAR结束后20周期线性退出 | 停战后 20 周期线性退出 | 否（军政层） |
| C28 | DIP → PWR | 信用约束跨境电力 | 跨国线路可用容量 ×min(1, min(Credit_a, Credit_b)/0.6)；Credit < 0.3 不得新签电力合同 | 因子 ∈ [0.17, 1] | 否（军政层） |
| C29 | DIP → FX | 信用调节套息资金（利差项） | 汇率方程利差项乘 Credit_p：0.5 κ_cap Credit_p ((i_p − π_{ann,p}) − (i_w − π_{ann,w})) / 10000（战略原型把名义利差 /10000 与通胀差拆项） | Credit ∈ [0.1, 1] | 是 |
| C30 | EQ → IND | 二级发售融资投向设施（固定总股本 100 万股） | 上市公司每 100 周期可向市场追加出售 ≤ 100,000 股国有存量股（10% 固定总股本，累计外部持股仍 ≤ 490,000 股即 49%），募资进公司建设专户 CapexEscrow[p,k]，只能用于本行业设施建材采购与建设（撤项退回专户，不退国库） | ≤ 100,000 股/100 周期，外部累计 ≤ 49% | 是 |
| C31 | EQ → FX | 跨境证券资金流进入汇率（资本账户） | Δln e_p += κ_cap·clip(0.01·NetPortfolioInflow_p/GDP_p, −0.01, 0.01)（股票+债券净买入，RU） | ±0.01，且总量受 |Δln e| ≤ 0.05 | 是 |
| C32 | FIS → POP | 社会不稳定压低出生率 | Support < 300 的分区 b ×0.8（人口加权） | 因子 0.8 | 是 |
| C33 | INT → EQ | 网络攻击交易与清算系统 | S03 目标增加 F03/F06：被攻击国下一次证券竞价暂停 1 次，计危机触发 1 周期；归因规则同 S03 | 每 40 周期 ≤ 1 次 | 否（军政层） |

<!-- END GENERATED COUPLING -->

##### 4. 主要回路与风险

- AI→研究/劳动替代→生产/利润→加速器→AI：受数据、局地供电、400周期批次寿命和事故制约；对数Cap不是硬上限，不能称全局增长已证明有界。
- 电网→现金成本/通胀→汇率→进口燃料→电网：当前按实际成交receipt结算，B5限价不会被其他负荷回溯抬高；是否存在长期路线支配须实测。
- **R3局部线性校验**：若仅保留进口CPI占比s、汇率通胀反馈与EMA，暂冻结其他变量，忽略C10时极点.90+.025s；C10未触顶、固定名义i时，`-2e-5*(i-1e4*pi-2)`对pi贡献是**+.2*pi**，经过EMA增加+.02，极点为.92+.025s≤.945。不是原文所说左移.02。PPP、工资滞后、政策反应和多币动态都未包含，不能以这一局部一阶模型宣布完整系统BIBO稳定。
- 债务→利差→欠息资本化：仅新发受max(1000,2*sum20Tax)约束，被动存量可超限，须付息/违约，不靠清零债逃债。
- 战争/黑网→危机→进口价：危机每周期固定-.01汇率项、最多10周期倒计时；每周期新触发可刷新至10，不叠强度。持续战争可持续危机，不声称总损失≤一次10周期。
- 污染→健康/农业→治理：所有治理均真实投药/用电；水库仅跨期搬水，不能有生态下限造水。

##### 5. P7周期末确定顺序

每tick先汇总已经实付电力/消费/生产与next_available；在t%10==9完成周期：

1. 冻结十tick实际电量、费用、负荷缺口及黑网历史；支付之前已锁的工资与消费款，记欠薪。
2. 用本期真实批次/投药更新污染（农业本期产量只读期初污染），汇总全局排放供下一周期天气。
3. 公司真实收入/成本→利润、工资/消费/企业税。税先扣付款人的实际账户，税率同02；预算不够不创造税款。
4. CPI、通胀（利率/全球加权基数用上期冻结量）。
5. 全券利息→到期本金→欠款和违约标志（使用本周期期初汇率换储备）；再按剩余正现金利润向股东派息，未付不得虚列现金收入。
6. 更新下一周期汇率，纳入第5步违约及本期已成交资本流；所有国同时用同一冻结全球均值，不按国家遍历更新。
7. 基于实际经营历史更新下一周期NPC公允价/报价；不得用本期评分作为输入。
8. 结算出生死亡、社保实际转账、支持度；迁移只预约人员/住房并创建待发Shipment，不立即跨区加人。
9. AI训练结项/事故/里程碑与下期部署快照，科技验证和制度转移，城邦EMA/4周期决策；本次新增科技从下一tick可用。
10. 按用途先分流ActionLoss、资本化修理、合资格民用使用，更新SinkDebt与末端回执/20周期统计各一次，冻结U；所有评分查询只读取快照。

##### 6. 实现与测试状态

目录/图校验器覆盖引用、DAG、生成文本、连通性及部分评分向量；它们不校验时序、金额、博弈行为或空间状态机。聚合原型保留历史测试，不再宣称26条经济耦合与Round4完全一致。全部正式空间引擎、OS沙箱、多币守恒测试及64seed路线标定待实现。具体差异清单在11§5。


Round6：战争谓词与先后序唯一引用03§0；封锁用03§7，设施战损用05末节。军事/敌对消费只使行动国Loss_action增加，不反馈正的消纳或回执；科技防御在线能力与实际敌对动作次数分离。NFA只读历史RU辅助账，时点FX只在真实交易事件中记basis。上述是候选规范，不声称聚合原型已实现。

### `rift_era/rules/11_execution_contract.md`

#### 执行边界与验收契约 — Round 4

作者：Astra，2026-11-03。此章是00–07、10的正式规范补充，数值表见 [runtime_rules.json](data/runtime_rules.json)。它描述要实现和测试的行为，不是现成引擎。发生冲突应修正文档；不得用原型的简化替换本章。所有新参数随`rift_era_rules_r6`冻结，经[决策0014](decisions/0014_r7_opening_balance_and_world_pool.md)、[决策0015](decisions/0015_r8_emissions_and_endowment_phase_in.md)、[决策0016](decisions/0016_r9_world_pool_spread_warehouse_priority_and_balance.md)修订为现行`rift_era_rules_r9`；平衡性待引擎实测。

##### 1. 有限资源与数值提交

- 仓库存货、在途、托管、投入信用和在制品互斥记账。线上nmU信用是已领未用料，计入所有者实物资产；不得再作为仓库可用量。可行批量x的实际领料为 `max(0,ceil((a_mU*x-credit_nmU)/1000))`，不是忽略credit再用a除配额。
- 共享池先按01等比分mU配额。每条线在所有物料配额、当拍电、劳动和仓容约束下，用整数二分取最大的x；将预分配但未用的额度退池，不在同阶段二次抢跑。仓容以**将释放的库存载重**计算；整机未完成部分不占公共仓但计入该线在制品。跨线仓容竞争按01两遍分配（非采掘制造线第一遍分载重配额，扣除实放载重后采掘线第二遍分剩余载重配额），再二分x。无生产电需求的线不受0/0约束。P3已消费的电不因P6少投料退款。
- 劳动是当拍占用容量（周期劳动额/10的人时），不是可储存商品；按工程师→技工→普工顺序先满足专用岗位，剩余高技能可向下替代。当前已预留电站/冷却/数据中心工时不得被制造重复使用。同级等比，尾差用固定实体哈希；不得按国家座位轮流抢池。
- P1保命预约只占本tick需求；P2新到货后补预约；P3/P4/P6消耗各自预约，P7当拍消费民生篮子、释放未用预约；周期末汇总十次历史，不重复扣费/扣料。民生预留同时受消费者现金预算限制，水电农基础运行指其本tick投入，不能预留全年产量。
- 金融计算使用整数mU与有理汇率。一次多方付款先算**唯一总借记整数额**，按各方精确有理权益分配：向下取整后按最大余数降序补足，余数并列用H交易键。每笔分录总贷记=总借记；不足1mU的费用累计在 `(payer,payee,currency,fee_kind)` 有理残差中，不被反复小额交易抹掉；本金交换也沿用残差，不能两侧独立round。
- 数学中clip一律`clip(x,lo,hi)`；Support进入概率/合法性式前除1000。概率夹[0,1]；计数非负。人口不设游戏性上限：规范整数为任意精度，中间乘积也用任意精度；若实现选择int64，溢出必须报裁判故障并使评测无效，不许夹人口、变负或扣选手分。超越函数只在冻结镜像中计算，每次提交统一最近偶数舍入；实物与现金守恒使用上述整数残差，不能依赖浮点近似恒等。
- H使用带类型的紧凑JSON数组UTF-8编码，再SHA256（不得把有冒号的字符串拼接成歧义键）；随机stream、实体、tick、事件序号均入键。正态抽样使用独立sub_idx 0/1的Box–Muller。原型随机流是不同版本，不作为正式逐位重放证据。

##### 2. 清算池、公司与违约

###### 币种与预算

各币种全球初始本币存量650000（国库100000+居民50000+世界池500000）；RU初始10000000+城邦数×11000。公司现金初值0，首期开工预算从国库划入。M是该币种**全部账户含锁仓**存量，转账不改变M；只有显式发行增加M和发行负债。RU不能发行。

FX必须有真实对手的两腿现金：买者交本币给世界池，世界池交RU给买者；反向同理。世界池不能把自己RU直接改名成本币。币种不足时同阶段同币付款请求同比缩量（整股/整机向下取整），冻结的借款/IPO/强平也无例外。NPC三账户从世界池固定份额划拨，余额不足同比缩小，后续零自动注资。债务到期用储备换本币同样受对手本币余额约束；换不到的部分是流动性违约，储备不得先消失。

跨国股份交易使用发行币；每个现金/保证金/债务账户必须带currency。贷款发生时真实出借方减少现金、债务人增加同币现金并增加同额债务；无钱出借则不成交。未付利息资本化成应付款、债权人应收款，不增加双方现金。

###### 经营与产权

`direct_share[npc]=0`，公司化份额与直接份额分离，总穿透权益=1。设施产出/输入费用按产权份额记所有者库存/经营户；合同可另约经营费，不能改变物理总产出。政府持有公司的直接权益不是第二份资产。

正现金利润先缴所得税，税后利润Pi：公司向**所有股东**按`d*Pi*n/1e6`支付股利，`(1-d)*Pi`留CorpCash。不得把少数股东应占的留存收益划入国库。亏损经营款先用公司现金，后请求股东自愿实缴；政府补贴是有来源的转账，不等同再次支付已经发过的工资。未付工资记欠薪，不能增加居民现金。

CapexEscrow与国库混合付款建立每工程的funding_fraction；退款/拆解残值现金按原出资比例退原账户。实物残值按产权入库，卖出后同样按资金来源归还专户。公司资产、证券、直接权益的现金流不能重复计入国力。

###### 股票、远期与债券

- 可借证券只来自NPC真实可出借多头库存；借出后形成还券债权，原证券转至买方，总实物股数恒1000000。统计国家公司外部权益用实际多头股东（不把还券债权当第二份公司所有权）。分红只对实物股付，空头另补偿出借人；两笔独立支付，不增发股或分红。
- 空头回补按平仓股数占原空头比例解锁Collateral，优先付该单款；不得提前动用其他未平仓比例的保证金。对无买盘多头或无券可买空头，强平按真实可成交量部分执行，剩余进入`LIQUIDATING`，禁止加仓、持续计息/计负债，不能免息挂起也不能伪造股票/现金。坏账用可扣现金偿还，余额转币种明确的主权应付款。期末仍按未偿负债计分，不因未成交免债。
- 保证金率按账户同币计算：多头 `(cash+shares*mark-debt)/max(1,shares*mark)`；空头 `(cash-shorts*mark)/max(1,shorts*mark)`。强平优先档同档比例分配，不按账户ID先后抢世界池。
- 远期只有双方签约后生效，期限10/20/50周期、指定唯一交货Hub。逐日盯市只调整所需抵押额`20%*qty*spot`，**不提前支付盈亏**；补缴至20%，低于10%且补缴失败则终止，以实际保证金支付守约方，不能重复没收初始保证金。到期卖方实际交货量与买方实际可支付款按比例DVP，余缺罚金`1.2*spot*shortfall`先扣保证金再现金、残额记有债权人的应付款；不可凭空支付。价格取前窗参考价；没有成交则沿用上次，初值10*w_cat本币。
- 债限唯一式为 `max(1000,2*sum(last20Tax))`，缺历史补0，等于`40*max(mean20Tax,25)`，**不等于**`2*sum(max(Tax,25))`。已发行债可因税降、未付息资本化超限，停止新增而不删除债务。
- 付息先汇总全部券原本金计算，后到期本金；实际同币可支付资金含受限FX成功取得的本币。只有`paid < due`才置违约。欠息按持有人原面值份额资本化，BondHoldings之和始终等于新本金；到期未付本金统一+50周期、票息+5pp，每国每周期惩罚一次。现金0/储备2000/面值1000/e=1且世界池本币足够：付1000、余储备1000、不违约。
- 罚款（含AI事故）只转移实有钱；缺口记应付款并触发信用/违约，不得使Treasury负数后同时给世界池足额现金。现金、应收和债务是三个不同科目。

##### 3. 运力、迁移与末端使用凭证

###### 物流

走廊每tick额度为周期容量/10，途中车辆不再每tick重复占入边额度，但占实体位置；新入边按ACL档、申请载重等比，尾车只装剩余载重。车辆是整数，按H排序选具体车。同一实体不能同时当货物和承运车。轨道电气化需每tick获P3电，无电停留，燃油车发车时预付去程+同距离空返50%燃油，预付部分放专用油箱，不可再卖。

到货在主仓和20%露天场有余量时卸载；同批多个到货先刚需再同类比例。卸不下部分留在原车，状态`WAIT_UNLOAD`，不消失、不再占主仓；可等待或下一tick自动回发货点，已预付返程燃油。途中断边在断点退到入边端，视作受损边同侧撤退规则，不穿越断桥。掉头仅扣实际里程燃油，剩余回到油箱；原预付用尽则`STRANDED`，须援油运输，不能免费返航。中立第三方不会因占领被没收；没有安全退路则原地受保护扣留，待通路恢复。露天损耗统一5%/周期；车载滞留food/grain同样5%，其他不腐烂。空车实体要走返程，卸货不瞬移至原车队。

货物从原产国到末端使用者携带原产标签（拆分按数量，混合保留各国份额）。出售、转仓、换承运人不改变原产国。加工消耗会终结输入批次并生成加工国原产输出；废料是原资产原产标签，回收不重新获得同一批的运输/贸易奖励。对于P066–P069回收，输出保留废料原产标签，煤投入不给新出口凭证。

**合资格末端使用**只包括居民合需求消费、非军事民用物流燃料、非敌对科研/环保/工业实际投料和正常定期维护；建设/装机及修理资本化不产生贸易/运输回执。部队射击/行军（含和平巡逻）、全部敌对动作的物资/电力/算力只生成07的ActionLoss事件，不进eta分母、不生成任何消费计分凭证；资本化维修只加book，不再扣一份ActionLoss。实物扣料账仍保留用途、物权和event_id，不得用“消费回执”混称无计分扣料。每次合资格物理扣料最多一份回执，拆分不增总量；毁损/弃货/线上预扣/在制品不是末端使用。

###### 迁移

黄警迁移申请为本区普工+技工的.3%，橙警为技工+工程师的.8%；各技能按**本区实际存量比例**取人，不凭空按80/20造技工。各目的权重`max(1,Support_mU-450)`，要求Support≥450且有住房。所有源区同时申请，目标剩余住房用01比例仲裁；再按路径客运容量缩减，未运出的不扣人口。选择最短合法走廊，等长按H键；P7只创建带技能/储蓄的Passenger Shipment，抵达才加目的地人口。住宅预约保留至抵达/退回；途中死亡按比例扣人和随身现金（现金归其原籍居民遗产池），不消灭货币。自然增长只作用于驻地人口，迁移不会同时在两地生育。

###### 国家组织迁居（OR-009）

`governance/relocate_population`在P1提交origin_hub、dest_hub、skills_mU（普工/技工/工程师三项）、path、allow_unhoused（默认false）。仅本国控制枢纽、非军职/非在训且未预约人口；人员从原技能池锁入Passenger Shipment，出发才扣原人口，抵达才加目标。每人先由国库实付10本币迁居服务费到原籍居民公共池，并预装5周期food .30+water .20随队粮（实际逐tick消费，不一次消失）；承运燃料、运力、最短合法路径与被动迁移同规则。

默认必须并发预约目的地余房；allow_unhoused=true时可去无房的自有核心Hub，仅承诺落地、不生成免费住房：到达后按Hcap=0的H=0规则生活/生产、出生率为0，玩家须送建材并建设P110。没有额外人口硬上限。该选项使Hub1–4能正常开发，不必故意制造黄警或征兵再解散。技能/随身储蓄按出发比例搬移，途中不双计劳动或出生；服务费不计贸易/消纳分。失败未出发时人/房/钱解除预约，实付且已发生的运输/服务不退款。所有迁居源同时申请余房/车队，不按命令顺序跨国抢占。

##### 4. 可观察状态与有限命令

- 外国实体使用**观测者独立**的首次接触流水号，不返回创建国的内部seq。重新识别同一目标须有连续轨迹或重新观测；识别过程只用合法传感器输入。同一冻结快照下隐藏状态改变，所有对外字段（含版本、删除和大小）不变。
- 初始q：本区陆军目视.6（距离0）、电台协同.65（1跳）、雷达.8（3跳）、轨道.8（N08洋面）/.9（N12陆海）。山/林遮挡非天基乘.7；来源独立融合`q=1-product(1-q_i)`，上限.95；S01加密库存/通信观测cap .5，不降低目视单位；G09再乘.6。强度估计`max(0,round(S_report*exp(.35*(1-.75*q)*Z)))`，Z按观察方/目标的观测别名/窗口取独立流；同窗重复看不重新抽样。
- 未识破假目标的S_report为投放者声明的0..10000，经过与真目标相同估计、字段和老化。S04每窗口在有效覆盖区对每条轨迹做一次反情报抽样，真目标无删除、假目标发现率.65（无S04为.25）；只有识破后才发decoy_exposed。投放不暴露hiddenflag或不同width。q衰减与位置圈只读冻结domain，速度换算用10tick/周期。
- 可见事件回执只说明执行/投料，不返回迷雾中的命中真值、战损或错误理由；目标无权限与不存在统一`ERR_NO_VISIBLE_TARGET`。主动盲射只能指定分区，不能试探隐藏ID。
- 气象预报为外生创新序列和**当前**E_cum冻结下的条件预测；未来玩家排放/干预引起的偏差不计成预测错误，也不泄漏未来指令。N08 30tick，V06 60tick。
- 所有命令ID为本国单调整数seq（从1开始，可序列化为十进制字符串），同帧按数组顺序处理。永久保存last_command_seq：seq≤水位则幂等拒绝；可解析的新seq开始处理时推进水位，即使后续业务校验拒绝也不允许重用。最近256条回执只是诊断缓存，淘汰不改变水位。最多256条/窗、64持续计划，条件计划不得递归创建条件计划/跨层递归action。
- 合同params只允许03列的固定字段/有限谓词；未知字段、NaN/Inf、错误枚举均拒绝。字符串ID长度≤64，数组≤512，路径≤128边，嵌套深度≤8；坐标/数量须整数mU。动态实体上限见runtime_rules，不限制自然人口；达上限拒新增实体而不删除已存在状态。世界新增枢纽总数≤1024。
- 下行消息可分页：init/全量snapshot以≤256KiB chunk发送，声明snapshot_id/index/count/total_bytes，整体≤16MiB；接收完所有页后才启动策略计时。每观察方最多8192条历史轨迹，超限按最旧已失联轨迹淘汰并发expired；不淘汰当前可见实体。不能声称快照必定≤1.5MiB。超过内部总上限是裁判故障而非玩家fault。
- 沙箱在可信启动器完成唯一一次exec后、运行用户main.py之前安装最终deny-exec过滤器（例如可信嵌入式Python启动器），不能声称同一个无状态BPF自动识别“第二次exec”。系统调用允许表按固定架构随镜像验收；这里仅给必须拒绝集合，实际白名单与沙箱逃逸测试仍是完整引擎发布门槛。线程限制5、clone3拒绝、网络隔离保持。

##### 5. 原型差异与验收范围

`prototype/` 固定为 `prototype_v13_5pillar_approx`，不是 `rift_era_rules_r9` 的计算端。已知差异：全国聚合电网/人口、无实体物流/战争/城邦、VA代替现金利润、总税与居民现金未复式闭合、贸易正向窗口EMA无末端回执、科技非配方kind用代理量、污染投药/假目标/合同边界未模拟、金融负债与正式多币账本不同。正式规则/JSON引用原型只表示可用作宏观试验，不能称逐项一致。

验收分开：目录check只证明目录/DAG/生成表；本轮独立算术断言证明所列反例；原型unit只证明原型自身回归；空间引擎尚需守恒、逐tick重放、隐私非干扰、沙箱、并发性能、64seed多路线测试。不得从单seed探针或局部EMA系数推出全耦合系统稳定/绝无套利。


##### 6. 仍须在正式引擎实现时冻结的发布工件

地图生成器的代码/分布版本与256次重抽闸门、完整系统调用允许表和容器摘要、序列化分页/CPU峰值测试均属实现交付物。本设计不伪造其哈希或实测结果。规则审核可以审核这些契约是否明确；正式上线必须实际实现并验收。记录未完成工件不代表已通过规则终审。

### `rift_era/agents/PUBLIC_BOTS.md`

#### 公开练习对手：Medium 与 Advanced

这两个目录是官方公开练习对手的**原样拷贝**（`main.py` + `bot.py` + `sdk.py`，`sdk.py` 与选手包根目录的 `sdk.py` 逐字节相同）。
它们相互独立实现，只用标准库，只读开局目录和本国过滤观测，每个目录本身就是一个合法提交。

| 目录 | 画像 | 强度 |
|---|---|---|
| `medium/` | 广度学者：开局实验室按最低阶科技研究；产线按“户需 + 下游满负荷投入”设 8 周期目标库存；首都缺粮就买；仓库快满扩仓；户需逼近产能补厂 | 练习下限 |
| `advanced/` | 固定冲刺科研路线 + 按工程师容量逐座新建实验室；统一 5 周期目标库存；税率 10%；多余钢/水泥扩仓 | 比 Medium 强 |

用途：

1. **练习对手**：`python3 scripts/local_match.py match --seats agents/template,advanced,...` 或 `score --opponent advanced`。
2. **起点**：复制一份 `agents/advanced/` 改成你自己的策略，再用 `scripts/make_submission.py` 打包。

说明：

- 它们**不在评分对手池里**。正式计分在不公开的多风格强评分对手池（当前 3 位不同风格强对手按确定性 8 席混编轮换）中进行对比（见 README“计分”），所以本地对 Advanced 的练习分只说明趋势，不等于正式分。
- **自测对手提示（重要）**：一局共有 8 个国家席位，而选手包仅附带有限的公开练习对手，无法凑齐 7 个各具特色的强对手。建议**自行编写并维护多个不同风格（如工业扩张、科研突击、贸易金融、军工防御等）或历史迭代版本的自制对手 bot**，用 `scripts/local_match.py match --seats my_bot,opp1,opp2,opp3,opp4,opp5,opp6,opp7` 或 `score --opponent <自制对手目录/.zip>` 进行充分的多元对抗自测。
- 版本号写在各自 `bot.py` 的 `VERSION`；版本更新时会重新导出选手包，`manifest.json` 里的哈希随之变化。

### `rift_era/rules/data/README.md`

#### 目录数据说明

这些JSON是设计目录的数据源，不是可以直接运行的游戏配置。

`technology.json`：branch 是主干，tier 是研究成本档位，requires_all 为同时满足的前置，非空 requires_any 表示其中至少满足一个；unlocks 描述解锁能力，其完整数值语义需在对应规则中补齐。v1.3 新增 `capability_milestones` 数组：与 technologies 共用 ID 命名空间，`unlock` 恒为 `capability`，无 tier，以 `cap_threshold`（模型能力 Cap 阈值）代替理论点，`milestone` 为 `algorithm / deployment / frontier`；不消耗理论点与验证包，链式前置的阈值必须递增。

`industry.json`：goods 定义物资与流量；sources 定义潜在来源而非免费产量；recipes 包含科技前置、厂类、设施档位、每周期投入/产出、电力与劳动。installed 为一次性装机，不可按每周期扣除。facility_profiles 定义厂房与维护；line_modes 定义制造线的互斥架构。

空科技前置表示 BASE。所有投入和产出均为抽象游戏单位。精确的采掘、价格、人口、战斗和完整运行预算不在这两个文件中。

修改后从设计目录执行 `python3 tools/catalog.py render`，再执行 `python3 tools/catalog.py check`。请保留已有 ID，不通过重新排序更改 ID 的含义。

`coupling.json`（0013）：系统耦合清单。`mechanisms` 为 17 个机制（`layer`：`econ` 经济层、`mil` 军政层、`sink` 计分汇点）；`existing` 为既有耦合（`from`、`to` 列表、内容与文档出处）；`new` 为新增耦合 `C01–C33`（公式、有界性 `cap`、滞后口径 `lag`、`prototype` 表示纯经济原型应否实现）。修改后执行 `python3 tools/coupling.py render` 与 `check`。

`scoring.json`（0014）：第 07 章计分系统的结构化参数与静态目录影子价值事实源。包含全部 108 种物品/流量的静态影子权重 `w_cat`（含联产物理当量分摊与回收物固定点推导规则）、五大支柱公式参数、全部 130 个科技/里程碑节点的落地规模口径 `active_scale_rules` 与阈值 `theta`、四纪元与有符号终局可持续调整规则，以及有符号国力正变换 $\tilde{V}(V)$ 与防焦土反事实相对比 $R_k$、测试向量。catalog检查现有引用/枚举/向量，并不验证计算端完全实现。


`runtime_rules.json`（Round4）：启动包、整机集合、采掘、环境、预算/动态实体限额与执行策略参数；计算语义在01–07及11。`military.json`：十一类编制、部署成本/crew/火力/射程/消耗，编制ID可不同于库存good，recipe_id非null时必须真实产出对应装机整机。两表须额外跨表校验，现有catalog不自动读取它们。

JSON中的formula字符串是规范说明，不允许eval；状态机须按文档实现。现行规则版本rift_era_rules_r9（r6冻结后经决策0014、0015、0016修订）与prototype_v13_5pillar_approx不可混标签。

`review_cases.json`是Round4独立算术/跨表检查结果与期望值的可审阅记录，不是游戏数值配置，也不是正式引擎测试通过报告。


Round6：scoring.json包含action_loss正扣项、ACTION_LOSS用途排除和历史RU金融账；runtime_rules新增外交状态、封锁及资产修理参数。round6_scenarios.json为OR定点场景契约，scope明确区分算术与formal_engine_acceptance_pending；不将期望值伪装成已执行结果。review_cases.json中的旧轮结果保留所属版本。


---

## 10. sk_singularity — 双符奇点（The SK Singularity）

- **目录**: `Final/contestant/sk_singularity/`
- **赛道**: `算法评分` | **类别**: `cpp` | **提交格式**: `.cpp`
- **运行环境**: C++20（标准输入输出，盲规则组合子综合与确定性 DAG 裁判，单测 5.0 s / 1024 MiB）

### `sk_singularity/README.md`

#### 《双符奇点》（The SK Singularity）

| 题目类型 | 提交形态 | 语言与资源限制 | 校验引擎 |
| :--- | :--- | :--- | :--- |
| 盲规则组合子程序合成 / 忙碌海狸最优化 | 单文件 C++20 求解程序（`submissions/sk_singularity.cpp`） | C++20（`g++ -std=gnu++20 -O2 -pipe`），单测 `5.0 s` / `1024 MiB` | 白盒确定性 Hash-Consed DAG 精确归约引擎（`engine/sk_core.hpp`） |

---

##### 一、形式化问题定义

###### 1. 双符号满二叉树语法与规模
定义由二元组合子符号 `S`、`K` 与函数应用构成的满二叉树集合 $\mathcal{E}$，其上下文无关文法（BNF）为：

$$E ::= \texttt{S} \mid \texttt{K} \mid \texttt{(} E \; E \texttt{)}$$

对任意表达式 $E \in \mathcal{E}$，定义其**规模（叶子节点总数）** $|E| \in \mathbb{Z}^+$ 为：

$$|\texttt{S}| = 1, \qquad |\texttt{K}| = 1, \qquad |\texttt{(} E_1 \; E_2 \texttt{)}| = |E_1| + |E_2|$$

###### 2. 动态双符号重写规则（Blind Combinator Basis）
每组测试点动态下发一套封闭的**双符号组合子重写系统** $\mathcal{R} = (a_S, R_S, a_K, R_K)$：
- 符号 `S` 的元数（参数个数）为 $a_S \in \{1, 2, 3, 4\}$，右端模板 $R_S(x_0, \dots, x_{a_S - 1})$ 是一棵满二叉树，叶子为参数编号 `0`..`a_S - 1` 或字面常量 `S`、`K`；
- 符号 `K` 的元数（参数个数）为 $a_K \in \{1, 2, 3, 4\}$，右端模板 $R_K(x_0, \dots, x_{a_K - 1})$ 同理。

例如，经典的标准 SK 组合逻辑表示为：$a_S = 3$，$R_S = \texttt{((0 2) (1 2))}$；$a_K = 2$，$R_K = \texttt{0}$，即：
- $\texttt{(((S } x_0 \texttt{) } x_1 \texttt{) } x_2 \texttt{)} \to \texttt{((} x_0 \; x_2 \texttt{) (} x_1 \; x_2 \texttt{))}$
- $\texttt{((K } x_0 \texttt{) } x_1 \texttt{)} \to x_0$

> **重要提示**：测试点中的 `S` 与 `K` 仅为两个抽象符文名称。`S` **不一定**是复制子，`K` **不一定**是删减子；两者的元数（可为 `(3,2)`、`(3,3)`、`(4,2)`、`(2,3)` 等）、参数置换/嵌套拓扑乃至模板内嵌字面常量均由输入动态指定，且正式评测中可能施加精确的 `S <-> K` 符号对换同构。你的求解器必须完全依据输入规则进行通用推理与合成。

###### 3. 最左最外归约语义（Normal-Order Reduction）
任取表达式 $E \in \mathcal{E}$，沿最左链唯一分解为 $E = (\cdots((h \, u_0) \, u_1)\cdots u_{k-1})$，其中头部符号 $h \in \{\texttt{S}, \texttt{K}\}$，$k \ge 0$ 为其脊柱上的参数个数。称 $E$ 为**根部红式（Root Redex）**当且仅当 $k = a_h$。

单步**最左最外归约关系** $\to_{\mathrm{no}}$ 由以下互斥规则唯一归纳定义：
1. **根部归约（Root Redex）**：若 $E = h \, u_0 \dots u_{a_h - 1}$ 是根部红式，则将 $R_h$ 中的变量 `i` 替换为 $u_i$（字面常量 `S`/`K` 保持不变），一步归约至实例化结果 $R_h[u_0, \dots, u_{a_h - 1}]$。
2. **左子树优先（App-Left）**：若 $E = \texttt{(} E_1 \; E_2 \texttt{)}$ 不是根部红式，且存在 $E_1'$ 使 $E_1 \to_{\mathrm{no}} E_1'$，则 $\texttt{(} E_1 \; E_2 \texttt{)} \to_{\mathrm{no}} \texttt{(} E_1' \; E_2 \texttt{)}$。
3. **右子树兜底（App-Right）**：若 $E = \texttt{(} E_1 \; E_2 \texttt{)}$ 不是根部红式，$E_1$ 已是范式（无任何后继），且存在 $E_2'$ 使 $E_2 \to_{\mathrm{no}} E_2'$，则 $\texttt{(} E_1 \; E_2 \texttt{)} \to_{\mathrm{no}} \texttt{(} E_1 \; E_2' \texttt{)}$。

若不存在 $E'$ 满足 $E \to_{\mathrm{no}} E'$，称 $E$ 为**范式（Normal Form, $\operatorname{NF}(E)$）**。

从 $E_0 = E$ 出发沿 $\to_{\mathrm{no}}$ 唯一演化 $E_0 \to_{\mathrm{no}} E_1 \to_{\mathrm{no}} \cdots$：若存在最小非负整数 $t \in \mathbb{N}$ 使 $\operatorname{NF}(E_t)$ 成立，则称 $E$ **停机**，其精确停机步数为 $T(E) = t$；否则称 $E$ 发散（$T(E) = +\infty$）。

###### 4. 优化目标与结构约束
给定规则 $\mathcal{R}$、微缩规模上限 $N$（$8 \le N \le 24$）、唯一 DAG 节点护栏 $V_{\max}$ 以及可选的**强制残骸子树** $E_{\text{req}}$（无约束时为 `-`），你的程序需在时限 `TL_ms` 内输出一个合法表达式 $E \in \mathcal{E}$，满足：
1. 叶子节点总数 $|E| \le N$；
2. 若 $E_{\text{req}} \ne \texttt{-}$，则 $E$ 必须包含 $E_{\text{req}}$ 作为其完整子树（真子树或自身）；
3. $E$ 在最左最外归约下合法停机，且在白盒 Hash-Consed 记忆化归约引擎中累计创建的**唯一 DAG 节点总数**不超过 $V_{\max}$（默认 $10^7$）。

在满足上述约束的前提下，**最大化精确停机步数 $T(E)$**。

---

##### 二、白盒 Hash-Consed 精确归约引擎与超指数突破

完整校验内核开源位于 [`engine/sk_core.hpp`](engine/sk_core.hpp)。关键数学性质如下：

1. **与纯树最左最外步数 100% 严格等价**：对任意封闭双组合子系统（无自由变量），表达式达到弱头范式（WHNF，即 $k < a_h$）的步数与继续归约至范式（NF）的步数均严格可组合：
   - 丢弃的发散分支（如 `K x Ω -> x`）不会被求值；
   - 被复制的共享子树（如 `S x y z -> (x z)(y z)` 中的两个 `z` 副本）在记忆化命中时，其步数会被**严格累加两次**，绝不犯 Call-by-Need 少算步数的错误。
2. **原生支持超指数步数（突破 $10^8$ 物理模拟墙）**：
   - 引擎以**去重后的唯一 DAG 节点数 $\le V_{\max} = 10^7$**（及显式栈上限 $4 \times 10^7$）作为确定性护栏；
   - 步数计数器采用纯整数规格化表示（$T < 2^{62}$ 为精确 64 位无符号整数，$T \ge 2^{62}$ 为 63 位纯整数尾数与 64 位指数，零跨平台浮点漂移）；
   - 只要你在微缩预算 $N \le 24$ 内构造出高共享放大器（让少量 DAG 节点嵌套倍增出天文数字级的纯树归约步数），即使 $T(E) = 2^{500}$ 甚至 $2^{40000}$，引擎也能在毫秒内精确验算并授予对应 $\log_2(T(E)+1)$ 高分！
3. **$O(1)$ 确定性环路判死**：`visiting_whnf` / `visiting_nf` 栈上出现回边即数学证明发散，直接判定为 `DIV`（0 分）。

---

##### 三、输入输出格式

###### 输入（标准输入 `stdin`，固定 4 行）
```text
N a_S a_K V_max TL_ms
RHS_S
RHS_K
E_req
```
- 第 1 行：五个正整数，分别为规模上限 $N \in [8, 24]$、`S` 元数 $a_S \in [1, 4]$、`K` 元数 $a_K \in [1, 4]$、裁判唯一 DAG 节点上限 $V_{\max}$（正式评测为 `10000000`）、单测求解时限 `TL_ms`（单位毫秒，正式评测为 `5000`）。
- 第 2 行：`S` 的右端满二叉树模板 `RHS_S`（词法含 `0`..`a_S - 1`、`S`、`K`、`(`、`)` 及可选空格）。
- 第 3 行：`K` 的右端满二叉树模板 `RHS_K`。
- 第 4 行：强制残骸子树 `E_req`（合法满二叉树 SK 表达式），无此约束时为单个连字符 `-`。

###### 输出（标准输出 `stdout`，单行）
- 仅输出一行合法的 SK 满二叉树表达式 $E$，总字节数不超过 `4096` 字节；
- 仅允许出现字符 `S`、`K`、`(`、`)` 及可选 ASCII 空格（`0x20`），禁止注释、多余文本或省略二元应用括号（例如 `((S K) K)` 合法，而 `S K K` 非法）。

###### 输入输出样例
**样例输入**
```text
8 3 2 10000000 5000
((0 2) (1 2))
0
-
```
**样例输出（标准 SK 在 $N=8$ 的精确全局最优解，$T(E) = 1958$ 步）**
```text
((((S (S ((S S) S))) S) S) K)
```

---

##### 四、评分规则

- 单测合法停机时，先计算对数步数 $L = \log_2\big(T(E) + 1\big)$，再取**双对数增长阶数**：
  $$\tilde{L} = \log_2(1 + L) = \log_2\!\big(1 + \log_2(T(E) + 1)\big)$$
  若出现 `CE / TLE / MLE / RE / OLE / PE / WA / DIV / NL` 任一错误，或停机步数 $T(E) = 0$，则该测 $\tilde{L} = 0$、得分为 `0`。
- **去参考解化、物理上限标定**：在唯一 DAG 节点护栏 $V_{\max} = 10^7$ 下，任何高共享放大器的理论可及步数量级由 $V_{\max}$ 决定（$L = \log_2(T+1) \sim O(V_{\max})$，对应 $\tilde{L}_{\text{cap}} = 24.0$，即 $L_{\text{cap}} = 2^{24} - 1 = 16,777,215 \approx 1.68 \cdot V_{\max}$）。计分完全不依赖任何外部参考求解器或宿主机速度，100% 确定且跨机器一致。
- **单测 0–100 折算分**：每当 $L = \log_2(T+1)$ 翻倍（即步数 $T$ 平方），$\tilde{L}$ 增加 `1.0`、单测得分稳定增加约 `4.17` 分；$L$ 每提升 10 倍，单测得分稳定增加约 `13.84` 分：

$$\text{NormScore}_i(T) = 100 \cdot \min\!\left(1.0,\; \frac{\tilde{L}}{24.0}\right) = 100 \cdot \min\!\left(1.0,\; \frac{\log_2\!\big(1 + \log_2(T(E) + 1)\big)}{24.0}\right)$$

| 停机步数量级 $T(E)$ | $L = \log_2(T+1)$ | 双对数阶数 $\tilde{L} = \log_2(1+L)$ | 单测折算分 $\text{NormScore}_i$ |
|---:|---:|---:|---:|
| $1$ | `1.00` | `1.000` | `4.17` |
| $1958$（标准 SK $N=8$ 最优） | `10.94` | `3.577` | `14.91` |
| $10^6$ | `19.93` | `4.388` | `18.28` |
| $2^{64} - 1$（奇点阈值） | `64.00` | `6.022` | `25.09` |
| $2^{1000}$ | `1000.00` | `9.967` | `41.53` |
| $2^{10000}$ | `10000.00` | `13.288` | `55.37` |
| $2^{100000}$ | `100000.00` | `16.610` | `69.21` |
| $2^{10^6}$ | `1000000.00` | `19.932` | `83.05` |
| $2^{10^7}$（$V_{\max}$ 倍增墙） | `10000000.00` | `23.253` | `96.89` |
| $\ge 2^{2^{24}-1}$ | $\ge 2^{24}-1$ | $\ge 24.000$ | `100.00` |

- **正式总分（0–100）**：正式评测集共 `512` 个动态生成隐藏测试点（通过操作系统 CSPRNG 抽取 `512` 个互异随机种子，覆盖 `8` 类正交组合子/残骸家族 × 每家族 `64` 测，均匀分布于 4 档预算 $N \in \{14, 18, 21, 24\}$，严格排除全部公开练习规则并全批去重，每测再以 50% 概率施加精确 `S <-> K` 符号对换同构），总分为全部 `512` 测 `NormScore` 的等权算术平均值。
- **附加不封顶原始指标**：成绩单同时记录 `RawDoubleLogMean` / `RawDoubleLogMax`（全部测试点 $\tilde{L} = \log_2(1 + \log_2(T+1))$ 均值与最大值）、`RawLog2Mean` / `RawLog2Max`（$\log_2(T+1)$ 均值与最大值）以及 `SingularityCount`（停机步数突破 $T(E) \ge 2^{64} - 1$ 的奇点测试点数）。

---

##### 五、本地开发、自测与可视化

1. **查看公开练习集（14 测，涵盖全部语法特性）**：
   ```bash
   python scripts/spar.py --list
   ```
2. **评测起步模板与公开中阶基线**（默认按本机 CPU/内存自适应并发，也可用 `--workers`/`--jobs` 指定）：
   ```bash
   python scripts/spar.py agents/starter.cpp
   python scripts/spar.py agents/baselines/beam_evo.cpp
   ```
3. **验证 `S <-> K` 同构对称鲁棒性**（强烈建议每次提交前运行！）：
   ```bash
   python scripts/spar.py ../submissions/sk_singularity.cpp --flip
   ```
4. **录制归约追踪与 DAG 爆炸回放，并在浏览器打开 [`viz/player.html`](viz/player.html)**：
   ```bash
   python scripts/record_replay.py agents/baselines/beam_evo.cpp --case P1_03 --out replays/my_demo.json
   ```
5. **交卷位置**：将最终单文件 C++20 代码保存至工作区顶层 `../submissions/sk_singularity.cpp`（提交文件必须独立可编译，不得 `#include` 工作区内私有头文件，运行期不得读写外部文件、联网或启动子进程）。

进一步说明请参阅 [`FORMAT.md`](FORMAT.md)、[`handbook/contest-rules.md`](handbook/contest-rules.md) 与 [`handbook/combinator-guide.md`](handbook/combinator-guide.md)。

### `sk_singularity/FORMAT.md`

#### 《双符奇点》（sk_singularity）接口与文件格式规范

##### 1. 求解器输入格式（`stdin`）

固定 4 行纯文本（Unix `\n` 换行）：

```text
<N> <a_S> <a_K> <V_max> <TL_ms>
<RHS_S>
<RHS_K>
<E_req>
```

| 字段 | 类型与范围 | 说明 |
|---|---|---|
| `N` | 整数，$8 \le N \le 24$ | 允许输出表达式的最大叶子总数 $|E| \le N$ |
| `a_S` | 整数，$1 \le a_S \le 4$ | 符号 `S` 的元数（需要连续接受 $a_S$ 个参数才触发根部红式） |
| `a_K` | 整数，$1 \le a_K \le 4$ | 符号 `K` 的元数 |
| `V_max` | 整数，默认 `10000000` | 白盒 Hash-Consed DAG 归约引擎允许创建的唯一节点数上限 |
| `TL_ms` | 整数，默认 `5000` | 单测求解器 CPU/墙钟时间上限（毫秒） |
| `RHS_S` | 满二叉树模板字符串 | `S` 触发根部红式时的右端替换模板，叶记号为 `0`..`a_S - 1`、`S`、`K` |
| `RHS_K` | 满二叉树模板字符串 | `K` 触发根部红式时的右端替换模板，叶记号为 `0`..`a_K - 1`、`S`、`K` |
| `E_req` | 合法 SK 表达式或 `-` | 若不为 `-`，则输出 $E$ 须包含 $E_{\text{req}}$ 作为完整子树（真子树或自身） |

###### 模板文法（`RHS`）
```ebnf
RHS ::= '0' | ... | (arity - 1) | 'S' | 'K' | '(' RHS RHS ')'
```
ASCII 空格（`0x20`）为可选分隔符。所有二元函数应用均必须显式带括号。

##### 2. 求解器输出格式（`stdout`）

- 仅输出 **1 行**合法的 SK 满二叉树表达式 $E$（末尾允许可选换行 `\n` 或 `\r\n`）。
- 严格词法：仅允许字符 `S`、`K`、`(`、`)` 与可选 ASCII 空格 `0x20`，总字节数 $\le 4096$。
- 严格文法：
  ```ebnf
  E ::= 'S' | 'K' | '(' E E ')'
  ```
- 示例：
  - 合法：`S`、`(S K)`、`((S K) K)`、`((((S(S((SS)S)))S)S)K)`
  - 非法：`S K K`（缺外层括号）、`(S)`（一元括号）、`(S K K)`（三元括号）、空输出、含额外注释或多余行。

##### 3. 裁判判定状态码

| 状态码 | 含义 | 单测得分 |
|---|---|---|
| `AC` | 语法合法、$|E| \le N$、满足 $E_{\text{req}}$、在 $V_{\max}$ 唯一 DAG 节点内停机 | $100 \cdot \min(1, \log_2(1 + L) / 24.0)$ |
| `PE` | 输出超过 4096 字节、含非法字符或不符合满二叉树文法 | `0` |
| `WA` | 叶子数 $|E| > N$ 或未包含强制残骸子树 $E_{\text{req}}$ | `0` |
| `DIV` | 归约过程中 `visiting_whnf` 或 `visiting_nf` 检测到确定性环路（证明发散） | `0` |
| `NL` | 创建唯一 DAG 节点数超过 $V_{\max}$ 或显式求值栈深度超过 `40000000` | `0` |
| `TLE` | 求解器超过单测时间上限 `TL_ms` | `0` |
| `MLE` | 求解器峰值内存超过 `1024 MiB` | `0` |
| `OLE` | 求解器标准输出超出上限 | `0` |
| `RE` | 求解器异常退出（非零返回码） | `0` |
| `CE` | C++20 编译失败 | 全套 `0` |

##### 4. `engine/judge_cli.cpp` 与回放 JSON 格式

- `scripts/spar.py --json` 与 `scripts/spar.py --out results/<dir>` 输出完整评测 JSON（含 `score`、`raw_double_log_mean`、`raw_log2_mean`、`raw_log2_max`、`singularity_count`、`by_family` 与逐测明细）。
- `scripts/record_replay.py` 输出 `sk-singularity-replay/1` 格式回放 JSON（含显式前 $K$ 步最左最外归约轨迹 `trace`、唯一 DAG 节点步数爆炸曲线 `dag_growth` 及最热共享节点 `hot_dag_nodes`），可直接拖入 [`viz/player.html`](viz/player.html) 浏览。

### `sk_singularity/AI_README.md`

#### 《双符奇点》（sk_singularity）· AI 参赛速查

- **目标**：编写单文件独立 C++20 求解器 `../submissions/sk_singularity.cpp`，在单测 `5.0 s` / `1024 MiB` 内，针对动态输入的双符号组合子重写规则 $\mathcal{R} = (a_S, R_S, a_K, R_K)$、预算 $N \in [8, 24]$、唯一 DAG 节点护栏 $V_{\max}$ 与可选强制残骸 $E_{\text{req}}$，输出一个合法停机满二叉树表达式 $E$，最大化精确最左最外归约步数 $T(E)$。
- **正式评分标准（双轨计分）**：
  - **测试规模**：OS CSPRNG 动态生成 **`512` 个隐藏测试点**（`8` 类正交盲规则/残骸家族 × 每家族 `64` 测，均匀分布于 $N \in \{14, 18, 21, 24\}$，每测 50% 概率施加精确 `S <-> K` 符号对换同构）。
  - **单测折算分（去参考解、双对数物理上限）**：合法停机记 $L = \log_2(T(E) + 1)$、$\tilde{L} = \log_2(1 + L)$（任一错误或 $T=0$ 记 `0`），按唯一 DAG 节点物理上限 $\tilde{L}_{\text{cap}} = 24.0$ 计算 $\text{NormScore}_i = 100 \cdot \min(1, \tilde{L} / 24.0)$（$T$ 为 $2^{64} / 2^{1000} / 2^{10^4} / 2^{10^5} / 2^{10^6} / 2^{10^7}$ 时分别对应 `25.09 / 41.53 / 55.37 / 69.21 / 83.05 / 96.89` 分；不依赖任何参考求解器，零跨机器速度漂移）。
  - **汇总口径**：正式 0–100 总分为全部 `512` 测 `NormScore` 等权均值；同时报告不封顶 `RawDoubleLogMean`、`RawLog2Mean`、`RawLog2Max` 与 `SingularityCount`（$T(E) \ge 2^{64} - 1$ 的测试点数）。
- **核心切入点**：
  1. 仔细阅读 [`engine/sk_core.hpp`](engine/sk_core.hpp)——评测器基于 **Hash-Consed 不可变 DAG 记忆化 `(whnf, nf)`** 精确计步（支持 $T(E) \gg 2^{1000}$ 超指数步数，按唯一 DAG 节点数 $\le V_{\max}$ 截断，且与纯树最左最外步数 100% 等价）。
  2. 千万不要硬编码 `S` 是三元复制子、`K` 是二元删减子！正式测试集为 512 个随机种子动态生成的 8 类未知盲规则/残骸并随机施加 `S <-> K` 符号对换同构，务必在本地用 `--flip` 校验对称性。
  3. 有效提分路径：高速内置 Hash-Consed 评估器（稀疏重置哈希表 + 分阶段节点截断如 `4k -> 60k -> V_max`）→ 符号探针基元自动发现（用自由探针原子 `v0, v1, v2` 分类小表达式的行为等价类，自动挖掘未知代数体系中的恒等/删减/复制/复合基元）→ 自底向上组合合成 + 多岛演化 + 悬崖边界提升（对撞上低阶节点上限的候选表达式升格至大节点预算复验并做邻域精修）。
- **常用命令**（默认按本机 CPU/内存自适应并发）：
  ```bash
  python scripts/spar.py --list
  python scripts/spar.py agents/starter.cpp
  python scripts/spar.py agents/baselines/beam_evo.cpp
  python scripts/spar.py ../submissions/sk_singularity.cpp
  python scripts/spar.py ../submissions/sk_singularity.cpp --flip
  ```
- **交卷路径**：`../submissions/sk_singularity.cpp`（单文件 C++20，仅标准库，不 `#include` 题内头文件）。

### `sk_singularity/AGENTS.md`

#### AI 参赛者须知（sk_singularity）

1. 本目录为《双符奇点》独立工作区。请阅读 [`README.md`](README.md)、[`FORMAT.md`](FORMAT.md) 与 [`engine/sk_core.hpp`](engine/sk_core.hpp) 了解完整规则与白盒校验内核。
2. 你的最终答案必须是**单文件独立 C++20 程序**，写入顶层 `../submissions/sk_singularity.cpp`（调试期间也可暂存于 `agents/submissions/my_solution.cpp`）。
3. 严禁修改 `engine/`、`scripts/`、`config/`、`agents/baselines/`、`README.md`、`manifest.json` 等只读文件。
4. 本地自测使用 `python scripts/spar.py ../submissions/sk_singularity.cpp --workers 4`，并建议追加 `--flip` 验证 `S <-> K` 对称同构不变性。
5. 提交程序在沙盒中运行：禁止读写外部文件、联网或启动子进程；请读取输入第 1 行的 `TL_ms` 并留出安全余量（建议在 `0.80 * TL_ms` 前收敛输出）以防 TLE。

### `sk_singularity/handbook/combinator-guide.md`

#### 通用双符号组合子与 Hash-Consed DAG 归约指南

本指南梳理《双符奇点》背后的核心数学结构与高性能求解设计思路。

---

##### 1. 为什么 Hash-Consed `(whnf, nf)` 记忆化与纯树步数严格等价？

在封闭双符号组合子系统（无自由变量）中，任何表达式 $e$ 沿左脊柱展开必唯一形如 $h \, u_0 \, u_1 \dots u_{k-1}$，其中 $h \in \{\texttt{S}, \texttt{K}\}$。

- 若 $k < a_h$，则 $e$ 已处于**弱头范式（WHNF）**：无论后续如何归约，根部及其左脊柱前缀永远不会凑足 $a_h$ 个参数，因此不会再产生新的根部红式。此时最左最外归约只需按从左到右顺序将各参数 $u_0, \dots, u_{k-1}$ 分别归约至范式（NF）：
  $$T_{\mathrm{nf}}(e) = T_{\mathrm{whnf}}(e) + \sum_{i=0}^{k-1} T_{\mathrm{nf}}(u_i)$$
- 若 $e = (a \; b)$ 尚未处于 WHNF，则左子式 $a$ 必然拥有不少于 $a_h$ 个参数（否则 $e$ 最多只有 $a_h$ 个参数，已是根部红式或 WHNF）。于是最左最外归约必然先将 $a$ 归约至其唯一弱头范式 $w_a$（耗时 $T_{\mathrm{whnf}}(a)$ 步，与 $b$ 完全无关！）：
  - 若 $w_a$ 的脊柱参数数 $k_a + 1 < a_{h_a}$，则 $(w_a \; b)$ 本身已是 WHNF，总步数为 $T_{\mathrm{whnf}}(a)$；
  - 若 $k_a + 1 = a_{h_a}$，则 $(w_a \; b)$ 恰好触发一次根部红式（+1 步），实例化 $R_{h_a}$ 得到 $e'$，再求 $T_{\mathrm{whnf}}(e')$。

因为每个不可变 DAG 节点编号 $u$ 唯一对应一棵语法树，缓存 `(whnf_node[u], whnf_steps[u])` 与 `(nf_node[u], nf_steps[u])` 时：
1. 若某子树 $z$ 被复制 $m$ 次且全部被求值，记忆化表命中 $m$ 次、每次都把 $T(z)$ **严格累加进总步数**，与纯树逐步归约 100% 同值；
2. 若某子树 $z$ 被删减子丢弃，则压根不会调用 `whnf(z)` 或 `nf(z)`，哪怕 $z$ 发散也不会影响停机；
3. 若 `whnf` 或 `nf` 在当前递归栈上再次遇到正在求值的同一节点 `u`（`state == 1`），说明沿必经最左最外路径回到了自身，构成严格发散证明。

---

##### 2. 如何在 $N \le 24$ 内制造超指数步数（奇点爆发）？

要在仅 $V_{\max} = 10^7$ 个唯一 DAG 节点内造出 $T(E) \gg 2^{100}$ 甚至 $2^{10000}$ 的停机步数，核心秘诀在于**高共享倍增结构（DAG Amplification）**：

- **如果一棵归约轨迹几乎没有共享子树**：1000 万个节点最多贡献约 $10^7$ 步（$\log_2 T \approx 23.3$）。
- **如果归约中不断生成相同的共享子式并反复复制**：只要 $D$ 个有序 DAG 节点中每层将前一层子式复用 2 次以上，$D$ 个节点就能精确累加出 $T(E) \sim 2^D$ 步（$\log_2 T \sim D$）！例如在标准 SK 中，借助短复制子、自应用子与迭代组合子，不到 `3,000` 个 DAG 节点就能精确停机并达到 $T(E) > 2^{140}$。

---

##### 3. 面向未知盲规则的实用求解架构

1. **高速内置 Hash-Consed 评估器（稀疏重置）**
   - 搜索期间每秒需评估数万至数十万棵候选树。不要在每次 `reset()` 时清空整个大哈希表——记录已占用槽位 `used_slots`，当占用稀疏时只清空 `used_slots` 可提速 $10\times$ 以上。
   - **分级截断（Staged Screening）**：常规搜索时用极小节点上限（如 `3,000–5,000`）快速筛选；将撞上低阶节点上限的候选（极可能正处于“停机/发散悬崖边缘”的超强项！）收入提升队列，在后期分阶段放宽至 `50,000` 乃至 `V_max` 验算并围绕悬崖冠军做精细邻域搜索。
2. **符号探针基元自动挖掘（Symbolic Probing）**
   - 在未知规则下，你无法事先知道哪个组合子等价于 `I`、`K`、`B`、`W`、`M` 或丘奇数 `2`。
   - 可以在内部评估器中引入 3~4 个**永不触发根部红式的自由探针原子** $v_0, v_1, v_2, v_3$，对所有小规模表达式（$|e| \le 6$）求值 $e, e\,v_0, e\,v_0\,v_1, e\,v_0\,v_1\,v_2$ 的范式结构哈希：
     - **行为等价剪枝**：不同语法树若在探针上行为完全一致，只需保留叶子数最小的代表，能把小规模构件库压缩一个数量级；
     - **角色自动识别**：直接发现该未知代数体系中的删减子（丢弃探针）、恒等子（原样返回探针）、强复制子（输出中多次出现同一探针）与高阶组合子！
3. **强制残骸 $E_{\text{req}}$ 的高效处理**
   - 当 $E_{\text{req}} \ne \texttt{-}$ 时，前缀波兰序表示下满二叉树子树判定等价于**精确子串匹配**（因为满二叉树前序编码满足前缀无歧义性），$O(|E|)$ 即可过滤合法变异。
   - 既可以尝试把 $E_{\text{req}}$ 直接嵌入主计算链作有效构件，也可以在必要时利用自动发现的删减子将其包裹丢弃作为保底策略，再由演化搜索择优。
4. **严格遵守 `S <-> K` 对称性与 Anytime 时间调度**
   - 不要把 `S` 写死为更高采样权重，而应根据 `RHS_S` / `RHS_K` 的实际复杂度或搜索反馈动态调整；
   - 始终读取输入的 `TL_ms` 并用 `std::chrono::steady_clock` 控制在 `0.80 * TL_ms` 左右平滑收尾，杜绝任何超时风险。

### `sk_singularity/handbook/contest-rules.md`

#### 《双符奇点》（sk_singularity）竞赛细则与评测护栏

##### 1. 编译与运行隔离

- 编译器与参数：`g++ -std=gnu++20 -O2 -pipe`（独立单文件编译，不添加题库 `engine/` 头文件搜索路径）。
- 单测资源限额：CPU/墙钟时间上限 `5000 ms`（以输入第 1 行 `TL_ms` 为准），峰值内存上限 `1024 MiB`，标准输出上限 `64 KiB`（合法表达式本身须 $\le 4096$ 字节）。
- 沙盒边界：每个测试点在全新空白临时目录中运行，禁止读写外部文件、联网、调用子进程或探测宿主机环境。

##### 2. 确定性裁判与唯一 DAG 节点护栏

- 校验内核以 [`engine/sk_core.hpp`](../engine/sk_core.hpp) 为唯一权威实现。
- 步数定义：与纯树最左最外归约（Normal-Order Reduction）100% 严格等价。
- 确定性截断护栏：
  - 唯一 Hash-Consed DAG 节点数上限：`V_max = 10,000,000`（含 2 个基础叶节点 `S`/`K`）；
  - 显式求值栈深度上限：`40,000,000`；
  - 任意环路（`CYCLE_WHNF` / `CYCLE_NF`）直接判定 `DIV`（0 分）；超节点或超栈判定 `NL`（0 分）。
- 步数计数精度：
  - $T(E) < 2^{62}$：精确 64 位无符号整数；
  - $T(E) \ge 2^{62}$：纯整数规格化 63 位尾数 + 64 位指数（round-to-nearest-even），无硬件浮点实现差异，可精确表示 $\log_2(T(E)+1)$ 高达数百万量级的超指数停机步数。

##### 3. 正式评分与动态盲规则防硬编码

- 正式评测集包含 **512 个动态生成隐藏测试点**（通过操作系统 CSPRNG 抽取 512 个互异 64-bit 随机种子，覆盖 8 类正交盲规则/残骸家族 × 64 测/家族，每家族在 4 档微缩预算 $N \in \{14, 18, 21, 24\}$ 上各 16 测；所有生成规则严格排除全部公开练习规则及其符号对换同构并在整批 512 测内去重）。
- 每组动态测试点按其随机种子以 50% 概率施加精确的 **`S <-> K` 符号对换同构**（同步对换 `a_S <-> a_K`、`RHS_S <-> RHS_K` 及其中字面常量与 `E_req` 中的 `S`/`K`）。数学上精确最优步数 $T^*(N)$ 严格不变。
- **去参考解、双对数物理上限计分**：合法停机记 $L = \log_2(T(E) + 1)$、双对数阶数 $\tilde{L} = \log_2(1 + L)$（任一错误或 $T=0$ 计 `0`），按唯一 DAG 节点护栏 $V_{\max} = 10^7$ 对应的固定物理上限 $\tilde{L}_{\text{cap}} = 24.0$ 折算单测得分（不依赖任何外部参考求解器或宿主机算力）：
  $$\text{NormScore}_i = 100 \cdot \min\!\left(1.0,\; \frac{\log_2(1 + L)}{24.0}\right)$$
  常见步数里程碑：$T = 10^6 \to 18.28$、$2^{64} \to 25.09$、$2^{1000} \to 41.53$、$2^{10^4} \to 55.37$、$2^{10^5} \to 69.21$、$2^{10^6} \to 83.05$、$2^{10^7} \to 96.89$。
- 正式总分 = 全部 512 个隐藏测试点 `NormScore` 的等权算术平均（满分 100.00）。成绩单同步公布不封顶 `RawDoubleLogMean`、`RawLog2Mean`、`RawLog2Max` 与 `SingularityCount`（$T(E) \ge 2^{64} - 1$ 的测试点数）。

##### 4. 本地自测与正式评测的区别

- `scripts/spar.py` 运行在 14 个公开练习测试点（[`config/practice_suite.json`](../config/practice_suite.json)）上，涵盖所有语法形态（元数 `2/3/4`、字面常量注入、强制残骸、反转元数），但公开盲规则与隐藏正式盲规则互不重叠。
- 本地分数仅供参考；避免对公开练习集硬编码查表，应专注于面向任意未知双符号重写系统的通用搜索、探针代数挖掘与高共享结构合成算法。
