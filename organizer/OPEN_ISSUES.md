# Final 正式赛题待办

## 整套评分验收

- 10 题选手区（算法评分赛道 6 题 + 模型对抗赛道 4 题）通过纯净检查，所有 `spar.py --list` 可用。质谱分子鉴定（`ms_elucidation`）及其 6.01 GiB 数据库与 GPU 容器评分配置已分离至仓库根目录 `extra_ms/`。
- 策略对抗 4 题（`ai_training`、`cache_duel`、`kaggriculture`、`rift_era`）已归入 `final_roster.json` 的 `arena` 模型对抗赛道，不计入 `score_all.py` 最终算法总分；`sk_singularity` 已升级至去参考解双对数物理上限计分（`sk_singularity_v3`，`DOUBLE_LOG_CAP = 24.0`）。
- 本次已验证各题回归测试、成绩单边界和 Windows 沙箱冒烟用例。在正式评分机上用实际提交跑一次完整算法评分赛道 6 题端到端验收，确认耗时和汇总结果。
