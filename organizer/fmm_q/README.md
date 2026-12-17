# 《FMM?》（`fmm_q`）维护、校准与正式评测手册

本目录为原创 CPU 算子设计与优化候选题 **《FMM?》**（`fmm_q`）的完整题库与评测实现（位于仓库根目录备选池 `organizer/fmm_q/`，遵循 `designs/fmm_q/DESIGN.md` v2.8）。选手可见题面位于 `config/contestant_readme.md`。

## 目录结构

- `config/format.json`：私有 24 槽位规格（R1–R8 × A/B/C）、8 个公开标本配置与资源/计分参数。
- `config/public_format.json`：导出至选手包的匿名公开配置（仅含输入范围、资源限额与评分公式）。
- `config/contestant_readme.md`：导出至选手包的唯一客观题面（零剧透）。
- `config/scoring_v2.json`：冻结校验清单（锁定引擎、生成器、参考实现与测试集 SHA-256）。
- `config/calibration.json`：目标评测机硬件拓扑指纹与 `ref_exact` / `ref_dense_simd` / `ref_strong` 同机校准结果。
- `data/include/fmm_q.hpp`：选手实现头文件契约（64B 对齐、线程配额、`MediumView` / `PatchView`）。
- `data/samples/`：8 个匿名公开标本（`specimen_1..8.bin` + `.ref.bin` + 匿名 `manifest.json`）。
- `data/official/`：24 个私有正式测试点（`slot_01..24.bin` + `.ref.bin` + 私有 `manifest.json`，严禁导出）。
- `engine/`：`protocol.hpp`、`driver.cpp`、`host_runner.cpp`、`oracle_fp64.cpp`、`generator.py`、`common.py`、`policy.py`、`runner.py`、`metric.py`。
- `agents/starter.cpp` 与 `agents/baselines/imex_cgnr_omp.cpp`：公开起步模板与公开多线程基线。
- `agents/reference/`：私有精确计时锚点 `ref_exact.cpp`、无结构守门员 `ref_dense_simd.cpp` 与强算法参考 `ref_strong.cpp`（严禁导出）。
- `scripts/`：`build_samples.py`、`build_official.py`、`calibrate_machine.py`、`freeze_profile.py`、`spar.py`、`score.py`、`pack_contestant.py`。
- `tests/test_fmm_q.py`：数学恒等式、闭环证书、对齐与故障协议、精度判据与纯净导出回归测试。

## 常用维护命令

- **恢复原冻结数据**：按[仓库说明](../../README.md)校验并解压 `fmm_q_official_data.zip`，保留原版清单和配置。仅恢复文件无需执行下方第 1–5 步；继续沿用原校准结果评分，须使用原评测机和相同的编译器及绑核配置。[评分脚本](scripts/score.py)默认按文件内容校验 SHA-256；重新生成时，`manifest.json` 中的 `total_elapsed_s`、`solve_elapsed_s` 和 `oracle_peak_mem_mb` 都可能变化。
- **生成新版本或迁移评测机**：在独立副本中按需构建数据，再执行第 4–5 步。仅迁移评测机且沿用原数据时，跳过第 1–3 步，但评分前仍须在目标机重新校准并冻结（第 4–5 步）。请为新配置分配独立的 `--revision`，不要将其成绩与原冻结配置的成绩混报。

```bash
# 1. 构建并验证 8 个公开匿名标本（含 §3.4 全量配对机制验收）
python organizer/fmm_q/scripts/build_samples.py --threads 8

# 2. 执行 §8.3 第 2 步 R7 闭环+补丁阶梯预检（N = 4096, 8192, 16384, 32768）
python organizer/fmm_q/scripts/build_official.py --ladder-r7 --threads 8

# 3. 生成 24 个私有正式测试点与 FP64 认证真值（内存预算 < 512 MiB）
python organizer/fmm_q/scripts/build_official.py --threads 8

# 4. 服务器迁移 / 目标机一键同机校准（严格串行 scene_jobs=1，绑 8 物理核）
python organizer/fmm_q/scripts/calibrate_machine.py --mode official --threads 8 --anchor-repeats 1
# （可在公开标本上快速验证校准流水线：--mode samples）

# 5. 冻结 config/scoring_v2.json
python organizer/fmm_q/scripts/freeze_profile.py --revision local-fmmq-v2.8-01

# 6. 正式 24 场景串行评测
python organizer/fmm_q/scripts/score.py --src path/to/fmm_q.cpp --name candidate_a

# 7. 导出干净选手包至临时目录并校验零剧透纯净性
python organizer/fmm_q/scripts/pack_contestant.py --out /tmp/fmm_q_kit --force

# 8. 运行单元测试套件
python -m unittest discover -s organizer/fmm_q/tests -v
```

## 物理核拓扑隔离与服务器迁移说明

- **Windows**：`host_runner.cpp` 通过 `GetLogicalProcessorInformationEx(RelationProcessorCore)` 选取前 8 个物理核的首个逻辑处理器（避免 SMT 超线程争抢），经 Windows Job Object 施加 `JOB_OBJECT_LIMIT_AFFINITY`、`JOB_OBJECT_LIMIT_ACTIVE_PROCESS=1`、`JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` 与 `1024 + 64 MiB` 硬上限，并以 Job `PeakProcessMemoryUsed`/`PeakJobMemoryUsed` 判定 `1024 MiB` 内存红线。
- **Linux**：正式评测建议在独立 8 物理核 `cpuset` 中串行执行（`scene_jobs=1`），`host_runner.cpp` 施加 `sched_setaffinity` 与 `RLIMIT_AS=1344 MiB`，以 `wait4` `ru_maxrss` 判定 `1024 MiB` RSS 红线；编译环节经 `AVL_SANDBOX_WRAP --compile` 接入 `bubblewrap` 隔离。
- **服务器迁移**：迁移至目标评测机后，务必在同一编译器与 `cpuset`/绑核配置下重新运行 `calibrate_machine.py` 与 `freeze_profile.py`，更新 `config/calibration.json` 中的硬件拓扑指纹与 `T_ref_k`、`c_k`。
