# AVL Final Bench — GPT-6.2-Astra (`max` reasoning effort) Full 9-Problem Run (2026-11-26)

Sanitized contestant workspace, untouched final submissions, and official hidden-set scoring results from 9 independent sandboxed `gpt-6.2-astra` (`reasoning effort = max`) sessions across all 9 benchmark problems in `AVL-AFB-v1-pre`.

## Official Hidden-Set Scoring Results (8 / 9 Scored; `rift_era` Practice Probe Only)

> **Status note**: 8 of 9 problems (`ai_training`, `cache_duel`, `compression_singularity`, `ghost_rabbit`, `kaggriculture`, `mem_recall`, `minimum_effort`, `sk_singularity`) have completed full official hidden-set evaluation against the frozen `AVL-AFB-v1-pre` (`Final`) profiles under the Windows AppContainer + Job Object sandbox (`official = true`, 32 logical CPUs / 93.64 GiB RAM host).
> - `compression_singularity` hit a 60 s `gcc -O3` JIT compilation timeout on 1 of 512 cases under `--vm-mode auto` (even at `--jobs 4`) and was evaluated with `--vm-mode fast` (`vm.cpp` C++20 VM, `official = true`, `profile_revision = 2026-11-24-cs-sandbox-metrics`).
> - `rift_era` was verified with a 1-seed `400`-tick practice probe (`51.14 / 100`, `776.2 s` total: `384.6 s` shadow + `388.1 s` candidate including `75.1 s` atlas world acceptance). Extrapolated to the official `64 seeds × 28,800 ticks` clock, one match takes ~6.2 h (~12.4 h sequential shadow + candidate per seed against the 12 h `game_timeout_s = 43200` limit, ~30–37 h total on 24 workers), so full 28,800-tick `rift_era` official scoring remains pending.

| Problem | Submission File | Size | Official Hidden-Set Score | Local Public Self-Test (`scripts/spar.py`) |
|---|---|---:|---|---|
| **`ghost_rabbit`** | `submissions/ghost_rabbit.cpp` | 57,121 B | **100.00 / 100** (AC, 32/32, Raw: Singularity `+∞`, 7.9s) | 585/585 captures (100/100); blind stress 250/336 |
| **`minimum_effort`** | `submissions/minimum_effort.cpp` | 78,735 B | **76.94 / 100** (PC, 33/36 AC, Raw 91.00, Eff 0.846, 72.2s) | 3/3 AC E=1.000; 5,523 brute-force differential 100% match |
| **`cache_duel`** | `submissions/cache_duel.py` | 42,516 B | **74.59 / 100** (`defense=68.92`, `attack=80.26`, 2,688 games, 95% CI `[74.55, 74.64]`, 249.3s) | 64 matched seeds **86.85/100**, 1,824 games 0 faults |
| **`ai_training`** | `submissions/ai_training.zip` | 18,026 B | **73.98 / 100** (`solo=93.85`, `adv=54.10`, 576 games, 95% CI `[73.52, 74.42]`, 441.1s) | 24 fresh seeds avg **91.21** (144/144 wins, 0 faults) |
| **`mem_recall`** | `submissions/mem_recall.py` | 121,147 B | **69.29 / 100** (`0.6929` official macro, 18 sets: mem 0.7799 / en 0.5761 / zh 0.6298, 104.9s) | 18 dev sets macro 0.7172 (vs 0.5640 BM25) |
| **`kaggriculture`** | `submissions/kaggriculture.zip` | 19,565 B | **67.43 / 100** (`adv=67.43`, 384 games, 95% CI `[66.52, 68.35]`, 86.6s) | `spar.py` vs `champion`: **67.83/100** (2-0 cash); seed-3 check **77.20/100** |
| **`sk_singularity`** | `submissions/sk_singularity.cpp` | 88,614 B | **57.60 / 100** (AC, 512/512, `RawLog2Mean` 1253.81, `MaxLog2` 97270.62, **209/512 singularities**, 140.1s) | 14/14 AC 61.53 (S/K flipped 59.87) |
| **`compression_singularity`** | `submissions/compression_singularity.cpp` | 76,410 B | **30.92 / 100** (AC, 512/512, Raw 12,186.20, `--vm-mode fast`, 35.0s) | 8 public specimens 66.42/100, 226/226 checks |
| `rift_era` | `submissions/rift_era.zip` | 12,185 B | *Pending official 28,800-tick scoring* (1-seed 400-tick practice probe: **51.14 / 100**, `V=52.35` vs `V_shadow=50.02`, 776.2s) | `spar.py` **54.08–57.16**; two 2,000-tick 8-nation games #1 and #4, 0 faults |

- **8-problem official average (`evaluated_8prob_mean`)**: **`68.84 / 100`** (`550.75 / 8`)
- **9-problem official total (counting pending `rift_era` as 0)**: **`61.19 / 100`** (`550.75 / 9`)

## Inspecting the archive and rescoring under current rules

The scores above are from the frozen nine-problem `AVL-AFB-v1-pre` run. See the [archived score report](official_results/summary.json) for the results and the [run protocol](PROTOCOL.md) for the original setup.

The current Final roster averages six algorithm problems, including `fmm_q`, which has no submission in this archive. Its four arena problems do not count toward the algorithm total. Neither a default run nor `--track all` reproduces the archived 68.84 or 61.19 aggregates.

To rescore the archived submissions under today's algorithm rules, run from the repository root in a clean working copy with the current official data installed:

```bash
python organizer/score_all.py docs/benchmarks/gpt-6.2-astra-max-2026-11-26/submissions --track algorithm --name gpt_6_2_astra_max --out organizer/results/gpt_6_2_astra_max_current.json
```

The missing `fmm_q` submission counts as zero. The separate output path protects the default aggregate report, not the per-problem result files in that working copy.

## Directory Layout

- `submissions/` — Untouched final 9 submissions (SHA-256 checksums in `SHA256SUMS`)
- `official_results/` — Sanitized official `summary.json`, 8 per-problem official `*_leaderboard.json` reports, and `rift_era_practice_400ticks_probe.json`
- `workspace/<problem>/` — Sanitized contestant artifacts (`submission_unpacked/`, `agents/submissions/`, `results/`, `replays/`, `logs/`, `final_summary.txt`)
- `run_meta/` — Sanitized orchestration status & runner logs (`status.json`, `polish_status.json`, `runner.log`, `polish_runner.log`)
- `PROTOCOL.md` — Exact launch, sandbox, concurrency, and sanitization protocol
