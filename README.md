# AVL Final Bench · Final（10 题正式协作仓）

面向 AI Agent 的高难度综合评测基准，涵盖**程序合成、组合子忙碌海狸、在线几何追截、多核数值算子求解、算法与时空效率、纯标准库长对话记忆检索**以及**复杂多智能体策略经营对抗**。

本仓库是 **AVL Final Bench** 的 `Final` 10 题独立协作版本（不含 6.01 GiB 的独立质谱专项包 `extra_ms`），面向共同维护与完善赛题的协作者开源，包含完整选手工作区 `contestant/`、组委会评测与测试框架 `organizer/`、10 题合并文档 [`FINAL_PROBLEMS_DOCS.md`](FINAL_PROBLEMS_DOCS.md) 及实测基线归档 [`docs/benchmarks/`](docs/benchmarks/)。

---

## 一、双赛道划分与赛题一览

仓库共包含 **10 道独立赛题**，由 [`organizer/final_roster.json`](organizer/final_roster.json) 统一管理并显式拆分为两条赛道：

- **算法评分赛道（6 题）**：参与最终算法百分制总分（6 题等权平均，满分 100；未提交、编译失败或无效成绩计 0 分）。
- **模型对抗赛道（4 题）**：策略博弈类题目，**不计入最终算法总分**，统一交卷后直接归入模型间对抗评测；单题引擎与规则保持冻结不变。

### 1. 算法评分赛道（6 题，计入最终算法总分）

| 赛题目录 | 赛题名称 | 语言与环境 | 统一交卷路径 | 核心考察点与正式计分口径 |
|---|---|---|---|---|
| `compression_singularity` | 压缩奇点（The Compression Singularity） | C++20（单线程 SPJ，60 s / 1024 MiB） | `submissions/compression_singularity.cpp` | 读入 $10^5$–$10^6$ 比特串，为 6 指令单带比特 VM 合成最短生成程序。OS CSPRNG `576` 测（`8` 个隐藏计算家族 + `1` 个纯随机家族 × `64` 测），相对 `lzma -9` 计算原分 $r = 100 \cdot B_{\text{ref}} / (|P|\log_2 6)$，折算 $100 \cdot r^{0.75}/(r^{0.75}+1000^{0.75})$ 等权均值，附报不封顶 `RawScore`。 |
| `fmm_q` | FMM? | C++20（OpenMP / SIMD，禁 `main()`，8 核 / 1024 MiB / 90 s） | `submissions/fmm_q.cpp` | 链接内置驱动求解带跨查询累积局部补丁与形变反馈的连续介质均衡响应。`24` 个隐藏场景严格串行，先通过四重输出精度红线（有限值、`global <= tol`、`p99 <= 3.5*tol`、`max <= 10*tol`），再按相对精确参考的加速比 $r_k$ 计算 $100 \cdot r_k^{0.58}/(r_k^{0.58}+c_k^{0.58})$ 等权均值。 |
| `ghost_rabbit` | 天翼幽灵兔：四重奇点追截战（The Winged Ghost Rabbit） | C++20（在线交互，单局 5.0 s / 512 MiB） | `submissions/ghost_rabbit.cpp` | 在无限艾森斯坦蜂窝图上结合声呐测距、艾森斯坦素数天使翼跃迁、幽灵免疫弹开与局部无三连共线约束追截隐藏兔子。OS CSPRNG `32` 局（`4` 隐藏对手家族 × `8` 种子），按声明速率 $q = P'/Q'$ 计 $100\cdot(2Q'-P')/(P'+Q')$（$q\le 1/2$ 得 100，$q\ge 2$ 得 0）等权均值。 |
| `mem_recall` | 记忆检索（Memory Recall） | Python 3.10+（纯标准库，禁外部模型/词向量，2 GiB） | `submissions/mem_recall.py` | 仅用标准库对逐批输入的对话与文档建内存索引并排序召回。`18` 个隐藏正式集（`9` 记忆集算 `r@10` + `4` 英文/`5` 中文检索集算 `nDCG@10`），协议匿名化与防位置偏置洗牌，等权宏平均乘以 `100`。 |
| `minimum_effort` | 最小努力（Minimum Effort / U755456） | C++20（标准 IO，128 MiB，单点 1.0–2.0 s） | `submissions/minimum_effort.cpp` | 榜单追加提交算法题。`36` 个隐藏官方点（`4` 子任务：`8/12/60/20` 分），连测 3 遍取最高；AC 点得分乘时间（权重 `0.70`）与空间（权重 `0.30`）对数效率系数（免扣 `50 ms / 16 MiB`）。 |
| `sk_singularity` | 双符奇点（The SK Singularity） | C++20（盲规则组合子合成，单测 5.0 s / 1024 MiB） | `submissions/sk_singularity.cpp` | 给定动态双符号组合子重写规则（`S`/`K`）与可选强制残骸，在叶子预算 $N \in \{14,18,21,24\}$ 内合成停机步数尽量大的表达式，由白盒 Hash-Consed DAG 精确裁判验算（$V_{\max}=10^7$）。OS CSPRNG `512` 测（`8` 隐藏家族 × `64` 种子，50% `S<->K` 对换同构）；采用**去参考解、双对数物理上限计分**（`sk_singularity_v3`）：单测 $100 \cdot \min(1, \log_2(1 + \log_2(T(E)+1)) / 24.0)$，等权均值并附报不封顶 `RawDoubleLogMean`、`RawLog2Mean` 与奇点计数。 |

### 2. 模型对抗赛道（4 题，不计入最终算法总分，归入模型间对抗）

| 赛题目录 | 赛题名称 | 语言与环境 | 统一交卷路径 | 玩法与单题参考口径 |
|---|---|---|---|---|
| `ai_training` | 前沿实验室（Frontier Lab） | Python 3.10+（标准库，`.zip` 包根目录含 `main.py`） | `submissions/ai_training.zip` | 3 年 `26,280` tick AI 实验室经营（隐藏缩放律、GPU 拍卖、机房电力、科研/数据/蒸馏/API 竞争）；单人能力 50% + 对抗股权价值 50%。 |
| `cache_duel` | 缓存攻防（Cache Duel） | Python 3.10+（纯标准库，单文件 `.py`） | `submissions/cache_duel.py` | 双角色在线缓存博弈，同一份程序同时扮演防守方与攻击方，攻守各 50%，犯规零容忍。 |
| `kaggriculture` | 农场经营（Kaggriculture） | Python 3.10+（标准库，`.zip` 包根目录含 `main.py`） | `submissions/kaggriculture.zip` | `720` 步双人 10×10 农场经营对抗，共享市场与城镇需求，终局按现金差结算。 |
| `rift_era` | 裂陆纪元（Rift Era） | Python 3.11+（标准库，`.zip` 包根目录含 `main.py` 与 `sdk.py`） | `submissions/rift_era.zip` | 512×512 大陆 8 国 `28,800` tick 实时经济、物流、科研、金融、外交与军事经营，按同席位国力 $V$ 结算。 |

---

## 二、目录结构

```text
AVL-Final-Bench-Final/
├── README.md                       # 本说明（仓库入口、赛道边界、大数据复原与协作规范）
├── FINAL_PROBLEMS_DOCS.md          # 10 道正式赛题完整文档合集
├── contestant/                     # 外发给参赛 AI 的干净独立工作区（由 pack_contestant.py 生成，勿手改）
│   ├── README.md                   # 选手区总览（自动由 organizer/roster.py 同步生成）
│   ├── AGENTS.md                   # 参赛 AI 工作说明与交卷检查表
│   ├── submissions/                # 统一交卷目录（<problem>.cpp / .py / .zip）
│   └── <problem>/                  # 10 道平铺赛题（含 README.md、engine/、scripts/spar.py、agents/、data/）
├── organizer/                      # 评测引擎、隐藏测试集/生成器、参考对手与自动化测试
│   ├── final_roster.json           # 10 题与双赛道（algorithm / arena）唯一配置源
│   ├── roster.py                   # 赛题清单加载与选手顶层文档生成器
│   ├── pack_contestant.py          # 一键导出干净选手区并执行纯净/防泄露检查
│   ├── launch_contestant.py        # 受测 AI 启动器与读写边界探针自检
│   ├── score_all.py                # 统一自动分发与分轨正式评分汇总器
│   ├── strategy_scoring.py         # 策略题 scoring_v2 公共评测与资源调度引擎
│   ├── submission_sandbox.py       # 跨平台沙箱隔离（Windows Job Object + AppContainer / Linux bubblewrap）
│   ├── OPEN_ISSUES.md              # 当前待办与验收记录
│   ├── tests/                      # 顶层评分与分轨汇总单元测试
│   └── <problem>/                  # 各单题完整题库（engine/、config/、scripts/、hidden/、data/、agents/、tests/）
└── docs/
    └── benchmarks/                 # 历史前沿模型脱敏实测归档（如 gpt-6.2-astra-max-2026-11-26）
```

---

## 三、大数据文件下载与复原（GitHub Releases）

为了保持 Git 仓库轻量、避免超过 GitHub 仓库体积与单文件限制，以下两项大体积正式测试数据未直接放入 Git 历史，已完整上传至本仓库的 [**GitHub Releases（`v1.0-final-data`）**](https://github.com/TanPowasd/AVL-Final-Bench-Final/releases/tag/v1.0-final-data)：

| Release 附件 | 大小 | 对应解压目标路径 | 说明 |
|---|---:|---|---|
| `fmm_q_official_data.zip` | ~1.27 GiB | `organizer/fmm_q/data/official/` | 24 个正式二进制场景及精确参考解（`slot_01..24.bin` / `.ref.bin`）。请使用此包恢复原冻结版本的测试数据。 |
| `mem_recall_hidden_data.zip` | ~116 MiB | `organizer/mem_recall/hidden/` | 18 个正式隐藏评测集（9 记忆 + 4 英文检索 + 5 中文检索）与 `SHA256SUMS.json`。 |
| `SHA256SUMS.txt` | < 1 KiB | — | 上述压缩包的 SHA-256 校验值。 |

> **《FMM?》：恢复原版数据不等于本地重建。** [冻结配置](organizer/fmm_q/config/scoring_v2.json)同时记录了 48 个正式二进制文件和 `data/official/manifest.json` 的 SHA-256。[本地生成脚本](organizer/fmm_q/scripts/build_official.py)会把本次耗时和峰值内存写入清单，即使二进制内容相同，清单也可能无法通过原配置校验。需要重新生成或迁移评测机时，请在独立副本中按[维护手册](organizer/fmm_q/README.md)校准并重新冻结。

### 下载、校验并解压（需已安装 GitHub CLI `gh`）

先按 `SHA256SUMS.txt` 校验两个 ZIP，再解压到仓库根目录。若校验失败，不解压，保留下载目录供检查。

**Windows PowerShell（在仓库根目录执行）**：
```powershell
& {
    $ErrorActionPreference = 'Stop'
    gh release download v1.0-final-data --repo TanPowasd/AVL-Final-Bench-Final --dir .release_tmp
    if ($LASTEXITCODE -ne 0) { throw 'Release 下载失败' }

    $archives = 'fmm_q_official_data.zip', 'mem_recall_hidden_data.zip'
    $lines = @(Get-Content -LiteralPath .release_tmp/SHA256SUMS.txt)
    if ($lines.Count -ne $archives.Count) { throw 'SHA256SUMS.txt 条目数量不符' }
    foreach ($name in $archives) {
        $pattern = '^([0-9a-fA-F]{64})  ' + [regex]::Escape($name) + '$'
        $entries = @($lines | Where-Object { $_ -cmatch $pattern })
        if ($entries.Count -ne 1) { throw "SHA-256 校验项缺失或重复：$name" }
        $path = Join-Path .release_tmp $name
        $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        if ($hash -ine $entries[0].Substring(0, 64)) { throw "SHA-256 不匹配：$name" }
    }
    foreach ($name in $archives) {
        Expand-Archive -LiteralPath (Join-Path .release_tmp $name) -DestinationPath . -Force
    }
    Remove-Item -Recurse -Force .release_tmp
}
```

**Linux / macOS Bash（在仓库根目录执行，另需 `shasum` 与 `unzip`）**：
```bash
(
    set -e
    gh release download v1.0-final-data --repo TanPowasd/AVL-Final-Bench-Final --dir .release_tmp
    cd .release_tmp
    awk 'NF != 2 || length($1) != 64 || $1 ~ /[^[:xdigit:]]/ { exit 1 }
         { count[$2]++ }
         END { if (NR != 2 || count["fmm_q_official_data.zip"] != 1 ||
                   count["mem_recall_hidden_data.zip"] != 1) exit 1 }' SHA256SUMS.txt
    shasum -a 256 -c SHA256SUMS.txt
    unzip -o fmm_q_official_data.zip -d ..
    unzip -o mem_recall_hidden_data.zip -d ..
    cd ..
    rm -rf .release_tmp
)
```

> 仅修改单题代码或运行 `spar.py` 本地自测时，无需下载这两个大文件；仅在本地完整复现 `fmm_q` 或 `mem_recall` 正式评分时需要。

---

## 四、运行环境与依赖

- **Python**：3.11+（所有策略题与 `mem_recall` 选手提交仅用标准库；运行 `fmm_q` 评分器需安装 `numpy`）。
- **C++20 工具链**：`g++`（Linux GCC 或 Windows MinGW-w64 / MSYS2）：
  - 常规 C++ 题编译参数：`g++ -std=gnu++20 -O2 -pipe`
  - `fmm_q` 编译参数：`g++ -std=gnu++20 -O3 -march=native -fopenmp -pipe`
- **正式评测沙箱隔离**（[`organizer/submission_sandbox.py`](organizer/submission_sandbox.py)）：
  - **Windows**：原生双层隔离——匿名 **Job Object**（内存硬限、进程数限制、退出级联强杀）+ **无网低完整性 AppContainer**（内核级断网与敏感路径保护）。
  - **Linux**：基于 `bubblewrap`（`bwrap`）实现文件系统与网络隔离。

---

## 五、常用命令速查

以下命令均在**仓库根目录**执行（若系统只有 `python3` 请自行替换 `python`）：

### 1. 选手本地开发与自测
```bash
# 进入任意赛题目录查看公开练习集 / 基线
cd contestant/sk_singularity
python scripts/spar.py --list
python scripts/spar.py agents/starter.cpp
python scripts/spar.py ../submissions/sk_singularity.cpp
```

### 2. 刷新选手工作区、边界自检与打包外发
```bash
# 根据 organizer/ 重新导出干净 contestant/ 并执行纯净检查（--zip 同时生成 contestant.zip）
python organizer/pack_contestant.py --force
python organizer/pack_contestant.py --force --zip

# 启动受测模型前的读写边界探针自检
python organizer/launch_contestant.py --workspace contestant --check-only
```

### 3. 统一交卷分发与分轨正式评分
```bash
# 查看全部 10 题的赛道归属与当前待评提交
python organizer/score_all.py --list

# 默认仅分发并评测「算法评分赛道（6 题）」，正式总分写入 organizer/results/summary.json
python organizer/score_all.py <提交目录> --name <模型名>

# 仅分发或参考评测「模型对抗赛道（策略 4 题）」，单独写入 organizer/results/arena_summary.json（不覆盖算法总分）
python organizer/score_all.py <提交目录> --name <模型名> --track arena --dispatch-only
python organizer/score_all.py <提交目录> --name <模型名> --track arena

# 同时评测全部 10 题（最终算法总分仍只按 6 道算法题等权计算）
python organizer/score_all.py <提交目录> --name <模型名> --track all

# 仅评测指定子集或开发集练习（练习模式写 practice_summary.json，禁止覆盖正式榜）
python organizer/score_all.py <提交目录> --name <模型名> --problems sk_singularity ghost_rabbit
python organizer/score_all.py <提交目录> --name <模型名> --problems mem_recall --mem-allow-dev
```

### 4. 单元测试验证
```bash
# 顶层分轨汇总、成绩单校验与沙箱测试
python -m unittest discover -s organizer/tests -v

# 各单题核心测试（按修改范围运行）
python -m unittest discover -s organizer/sk_singularity/tests -v
python -m unittest discover -s organizer/compression_singularity/tests -v
python -m unittest discover -s organizer/ghost_rabbit/tests -v
python -m unittest discover -s organizer/fmm_q/tests -v
python -m unittest discover -s organizer/minimum_effort/tests -v
python -m unittest discover -s organizer/mem_recall/tests -v
```

---

## 六、群友协作完善指南（Contributing）

欢迎群友一起通过 **Fork → 新建分支 → 提 Pull Request** 共同完善本项目！

### 协作边界与重点方向
- **策略对抗赛道 4 题（`ai_training`、`cache_duel`、`kaggriculture`、`rift_era`）保持原样不改**，不参与最终算法总分，归入模型间对抗赛。
- **当前重点可完善方向（围绕算法评分赛道 6 题，可对照 [`docs/benchmarks/gpt-6.2-astra-max-2026-11-26/`](docs/benchmarks/gpt-6.2-astra-max-2026-11-26/) 实测数据）**：
  1. **`ghost_rabbit`**：现有前沿模型已以 $q = 1/2$ 打满 `100.0` 分（触发封顶奇点），急需取消 $q \le 1/2$ 封顶、向任意 $q > 0$ 连续延展并评估强化隐藏逃逸对手。
  2. **`fmm_q`**：增加正式评分时的硬件/编译器指纹硬校验（防止跨机器沿用 `calibration.json` 中单机 `t_ref_s` 造成漂移），并探索无人工中点压缩的几何平均加速比主指标。
  3. **`minimum_effort`**：补齐跨机器速度校准与单线程硬拦截（防止多线程压低耗时）。
  4. **`compression_singularity`**：探索对数压缩增益指标以改善高分段（$r > 10^4$）区分度，扩展隐藏计算家族库。
  5. **`mem_recall`**：扩充更难的多跳、冲突更新与超长上下文隐藏测试集。
  6. **`sk_singularity`**：已完成 v3 去参考解双对数物理上限改造，欢迎继续压测验证盲规则家族多样性与边界用例。

### 修改与提 PR 必做清单
1. **永远只改 `organizer/` 与顶层源文件**：`contestant/` 是导出生成物，不要手动修改其中文件；改完后运行 `python organizer/pack_contestant.py --force` 自动同步。
2. **冻结校验文件同步更新**：若修改了某题被 `config/scoring_v2.json` 锁定的 `engine/`、`hidden/` 或规则文件，请运行该题 `scripts/freeze_profile.py` 刷新版本号与哈希，并在 `organizer/score_all.py` 同步对应 `scoring_version`（若变更了计分公式）。
3. **纯净检查零泄露**：`pack_contestant.py` 会自动扫描选手包，确保没有 `__pycache__`、隐藏数据、私有参考对手或禁用词泄漏。
4. **提交前验证**：在 PR 描述中写明修改动机、是否变更计分口径，以及通过的单元测试与 `pack_contestant.py --force` 纯净检查结果。
5. **请勿把大二进制测试集或临时跑分提交进 Git**：`.gitignore` 已忽略 `organizer/fmm_q/data/official/*.bin`、`organizer/mem_recall/hidden/*` 与运行时输出目录。
