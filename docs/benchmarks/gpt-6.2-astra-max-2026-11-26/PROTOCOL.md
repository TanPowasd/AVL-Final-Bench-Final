# Evaluation & Run Protocol (`gpt-6.2-astra`, `reasoning effort = max`)

- **Model**: `gpt-6.2-astra` (`OpenAI Codex CLI v0.172.0`)
- **Reasoning effort**: `max` (`-c model_reasoning_effort="max"`)
- **Session isolation**: 9 completely independent Codex sessions (one per problem, no shared conversation history across problems), executed with 3-way concurrency (`max_workers = 3`).
- **Sandbox isolation**: Official `organizer/launch_contestant.py` Windows elevated sandbox profile (`--ignore-user-config`, `--ignore-rules`, `--skip-git-repo-check`, `network.enabled = false`, `web_search = "disabled"`, `mcp_servers = {}`, `organizer/` and `designs/` denied, `contestant/` read-only except `submissions/`, `logs/`, `.scratch/`, and each problem's `agents/submissions/`, `results/`, `replays/`, `logs/`).
- **Zero algorithm hints**: Initial prompts and anti-early-stop follow-up prompts specified only the target problem, submission path, local verification (`scripts/spar.py`), and completion/optimization requirement without algorithmic hints.
- **Anti-early-stop supervision**:
  - Automatic submission validation (file existence, non-starter, UTF-8/Python syntax, zip structure, `g++ -std=gnu++20 -O2 -pipe` compilation).
  - Automatic optimization follow-up round(s) within the same problem session when time and quota permitted; timeout-interrupted sessions were resumed cleanly in their own session to save and verify their strongest build.
  - No rate-limit reset credits were needed (`primary_used = 34%`, `reset_cards_used = 0`).
- **Sanitization**: All local user home paths, usernames, account identifiers, compiled binaries (`.exe`, `.pyc`, `__pycache__`), and non-benchmark files (`ms_elucidation`, `organizer/` hidden data) have been removed or redacted. All 9 files in `submissions/` are untouched byte-for-byte contestant outputs verified clean of personal paths/secrets.
