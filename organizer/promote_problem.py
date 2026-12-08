# -*- coding: utf-8 -*-
"""将备选池（仓库根目录）中的赛题选入或移出 Final 正式赛题集（Final/organizer/promote_problem.py）。

用法：
  # 查看备选池全部赛题及当前 Final 入选状态
  python Final/organizer/promote_problem.py --list

  # 选入正式赛题（可一次传多道；加 --pack 会立即导出 Final/contestant 并做纯净检查）
  python Final/organizer/promote_problem.py --add ai_training backbone cache_duel --pack

  # 从 Final 移出赛题（不影响仓库根目录备选池）
  python Final/organizer/promote_problem.py --remove cache_duel --pack

  # 从备选池同步已入选赛题及公共评分/沙箱模块的最新改动
  python Final/organizer/promote_problem.py --sync --pack
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

from roster import (
    FINAL_ROOT,
    ORGANIZER_ROOT,
    RESERVE_ROOT,
    arena_problems,
    get_problem_meta,
    infer_problem_meta,
    load_roster,
    save_roster,
    sync_suite_docs,
)

SKIP_DIR_NAMES = {"__pycache__", "logs", "shadow_cache", "_native_cache"}
SKIP_DESIGN_DIR_NAMES = SKIP_DIR_NAMES | {"replays"}
SKIP_SUFFIXES = {".pyc", ".pyo", ".exe", ".o", ".log"}
KEEP_RESULT_FILES = {"baseline.json", "baseline.txt", ".gitkeep"}


def discover_reserve_problems() -> list[str]:
    reserve_org = RESERVE_ROOT / "organizer"
    if not reserve_org.is_dir():
        return []
    found: list[str] = []
    for entry in sorted(reserve_org.iterdir(), key=lambda p: p.name):
        if not entry.is_dir():
            continue
        if (entry / "scripts" / "pack_contestant.py").is_file() or (entry / "scripts" / "score.py").is_file():
            found.append(entry.name)
    return found


def _copy_problem_organizer(prob: str) -> Path:
    src_root = RESERVE_ROOT / "organizer" / prob
    if not src_root.is_dir():
        raise FileNotFoundError(f"备选池中找不到赛题目录：{src_root}")
    dst_root = ORGANIZER_ROOT / prob
    if dst_root.exists():
        shutil.rmtree(dst_root)

    def _ignore(dirpath: str, names: list[str]) -> set[str]:
        rel = Path(dirpath).resolve().relative_to(src_root.resolve())
        rel_posix = "" if rel == Path(".") else rel.as_posix()
        ignored: set[str] = set()
        for name in names:
            full = Path(dirpath) / name
            if full.is_dir() and name in SKIP_DIR_NAMES:
                ignored.add(name)
                continue
            if full.is_file() and full.suffix.lower() in SKIP_SUFFIXES:
                ignored.add(name)
                continue
            if rel_posix == "results":
                if full.is_dir() or name not in KEEP_RESULT_FILES:
                    ignored.add(name)
            elif rel_posix == "agents/submissions":
                if full.is_dir() or (name not in (".gitkeep", "README.md") and not name.startswith("_")):
                    ignored.add(name)
            elif rel_posix == "replays":
                if full.is_dir() or (
                    name != ".gitkeep"
                    and not (name.startswith("replay_") and name.endswith(".json"))
                ):
                    ignored.add(name)
        return ignored

    shutil.copytree(src_root, dst_root, ignore=_ignore)

    # 确保运行时目录和占位文件完整
    for sub in ("results", "agents/submissions"):
        sub_dir = dst_root / sub
        if (src_root / sub).is_dir():
            sub_dir.mkdir(parents=True, exist_ok=True)
            gitkeep = sub_dir / ".gitkeep"
            if not gitkeep.exists():
                gitkeep.write_text("", encoding="utf-8", newline="\n")
    return dst_root


def _copy_problem_designs(prob: str) -> Path | None:
    src_design = RESERVE_ROOT / "designs" / prob
    dst_design = ORGANIZER_ROOT / prob / "designs"
    if not src_design.is_dir():
        return None
    if dst_design.exists():
        shutil.rmtree(dst_design)

    def _ignore(dirpath: str, names: list[str]) -> set[str]:
        rel = Path(dirpath).resolve().relative_to(src_design.resolve())
        rel_posix = "" if rel == Path(".") else rel.as_posix()
        ignored: set[str] = set()
        for name in names:
            full = Path(dirpath) / name
            if full.is_dir() and name in SKIP_DESIGN_DIR_NAMES:
                ignored.add(name)
            elif full.is_file() and full.suffix.lower() in SKIP_SUFFIXES:
                ignored.add(name)
            elif rel_posix == "prototype" and name == "results":
                ignored.add(name)
        return ignored

    shutil.copytree(src_design, dst_design, ignore=_ignore)
    return dst_design


def _large_public_data_matches(src_data: Path, dst_data: Path) -> bool:
    """快速校验已打包的大型只读公开数据目录（如 ms_elucidation）是否一致，避免重复复制数 GiB。"""
    src_m = src_data / "DATA_MANIFEST.json"
    dst_m = dst_data / "DATA_MANIFEST.json"
    if not (src_m.is_file() and dst_m.is_file()):
        return False
    try:
        if src_m.read_bytes() != dst_m.read_bytes():
            return False
        for rel in ("train.parquet", "dev/test.parquet", "dev/answer_key.parquet", "candidates/manifest.json"):
            sp = src_data / rel
            dp = dst_data / rel
            if not (sp.is_file() and dp.is_file()):
                return False
            if sp.stat().st_size != dp.stat().st_size:
                return False
            if rel.endswith(".json") and sp.read_bytes() != dp.read_bytes():
                return False
    except OSError:
        return False
    return True


def _copy_problem_contestant_data(prob: str) -> Path | None:
    """部分赛题（如 mem_recall、ms_elucidation）将公开数据放在 contestant/<prob>/data/ 并由 pack_contestant 保留。"""
    src_data = RESERVE_ROOT / "contestant" / prob / "data"
    src_org_data = RESERVE_ROOT / "organizer" / prob / "data"
    if not src_data.is_dir() or src_org_data.is_dir():
        return None
    dst_data = FINAL_ROOT / "contestant" / prob / "data"
    if dst_data.is_dir() and _large_public_data_matches(src_data, dst_data):
        return dst_data
    if dst_data.exists():
        shutil.rmtree(dst_data)
    dst_data.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(src_data, dst_data)
    return dst_data


def _sync_shared_infra() -> list[str]:
    synced: list[str] = []
    for filename in ("strategy_scoring.py", "submission_sandbox.py"):
        src = RESERVE_ROOT / "organizer" / filename
        dst = ORGANIZER_ROOT / filename
        if src.is_file():
            shutil.copy2(src, dst)
            synced.append(filename)
    return synced


def print_status(roster: dict) -> None:
    selected = set(roster.get("problems", []))
    arena = arena_problems(roster)
    reserve = discover_reserve_problems()
    all_probs = sorted(set(reserve) | set(roster.get("catalog", {}).keys()) | selected)
    print(f"备选池根目录：{RESERVE_ROOT}")
    print(f"Final 根目录：{FINAL_ROOT}")
    print(f"当前已入选：{len(selected)} / {len(reserve)} 题（算法评分 {len(selected - arena)} 题，模型对抗 {len(arena)} 题）")
    print("-" * 104)
    print(f"{'状态':<10s} {'赛道':<10s} {'赛题ID':<18s} {'类别':<10s} {'交卷后缀':<8s} 赛题名称")
    print("-" * 104)
    for prob in all_probs:
        status = "[已入选]" if prob in selected else "[备选]"
        track = ("模型对抗" if prob in arena else "算法评分") if prob in selected else "-"
        meta = get_problem_meta(prob, roster)
        print(
            f"{status:<10s} {track:<10s} {prob:<18s} {meta.get('category', '-'):<10s} "
            f"{meta.get('submission_ext', '-'):<8s} {meta.get('title', prob)}"
        )
    print("-" * 104)


def run_pack() -> None:
    pack_script = ORGANIZER_ROOT / "pack_contestant.py"
    cmd = [sys.executable, "-X", "utf8", str(pack_script), "--force"]
    subprocess.run(cmd, cwd=FINAL_ROOT, env={**os.environ, "PYTHONUTF8": "1"}, check=True)


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description="管理 Final 正式入选赛题清单（不影响仓库根目录备选池）")
    ap.add_argument("--list", action="store_true", help="列出备选池全部赛题及当前 Final 入选状态")
    ap.add_argument("--add", nargs="+", metavar="PROBLEM", help="从备选池复制并选入指定赛题")
    ap.add_argument("--remove", nargs="+", metavar="PROBLEM", help="从 Final 移除指定赛题（不修改备选池）")
    ap.add_argument("--sync", action="store_true", help="从备选池同步已入选赛题及公共评分/沙箱模块")
    ap.add_argument("--pack", action="store_true", help="变更完成后自动执行 Final/organizer/pack_contestant.py --force")
    ns = ap.parse_args()

    actions = sum(bool(x) for x in (ns.list, ns.add, ns.remove, ns.sync))
    if actions == 0:
        ns.list = True
    elif actions > 1:
        ap.error("--list、--add、--remove、--sync 每次仅能指定其中一项")

    roster = load_roster()

    if ns.list:
        print_status(roster)
        return

    available = set(discover_reserve_problems())

    if ns.add:
        unknown = [p for p in ns.add if p not in available]
        if unknown:
            raise SystemExit(
                f"备选池中找不到以下赛题：{', '.join(unknown)}\n"
                f"可用备选赛题：{', '.join(sorted(available))}"
            )
        selected = set(roster["problems"])
        arena = set(roster.get("arena", []))
        for prob in ns.add:
            dst_org = _copy_problem_organizer(prob)
            dst_des = _copy_problem_designs(prob)
            dst_dat = _copy_problem_contestant_data(prob)
            if prob not in roster["catalog"]:
                roster["catalog"][prob] = infer_problem_meta(prob, RESERVE_ROOT)
            selected.add(prob)
            if roster["catalog"][prob].get("category") == "strategy":
                arena.add(prob)
            extras = []
            if dst_des is not None:
                extras.append(f"organizer/{prob}/designs")
            if dst_dat is not None:
                extras.append(f"contestant/{prob}/data")
            extra_txt = f" (+ {', '.join(extras)})" if extras else ""
            print(f"  [已选入] {prob:<18s} -> {dst_org.relative_to(FINAL_ROOT).as_posix()}{extra_txt}")
        roster["problems"] = sorted(selected)
        roster["arena"] = sorted(arena)
        save_roster(roster)
        sync_suite_docs(roster)
        print(f"\n已更新正式赛题清单（共 {len(roster['problems'])} 题）：{roster['problems']}")

    elif ns.remove:
        selected = set(roster["problems"])
        arena = set(roster.get("arena", []))
        provisional = set(roster.get("provisional", []))
        for prob in ns.remove:
            removed_any = False
            if prob in selected:
                selected.remove(prob)
                removed_any = True
            arena.discard(prob)
            provisional.discard(prob)
            for target in (
                ORGANIZER_ROOT / prob,
                FINAL_ROOT / "designs" / prob,
                FINAL_ROOT / "contestant" / prob,
            ):
                if target.is_dir():
                    shutil.rmtree(target)
                    removed_any = True
            tag = "[已移除]" if removed_any else "[未入选]"
            print(f"  {tag} {prob}")
        roster["problems"] = sorted(selected)
        roster["arena"] = sorted(arena)
        roster["provisional"] = sorted(provisional)
        save_roster(roster)
        sync_suite_docs(roster)
        print(f"\n已更新正式赛题清单（剩余 {len(roster['problems'])} 题）：{roster['problems']}")

    elif ns.sync:
        synced_infra = _sync_shared_infra()
        if synced_infra:
            print(f"  [已同步公共模块] {', '.join(synced_infra)}")
        for prob in roster["problems"]:
            if prob not in available:
                print(f"  [跳过] 备选池中不存在 {prob}，保留 Final 本地副本")
                continue
            _copy_problem_organizer(prob)
            _copy_problem_designs(prob)
            _copy_problem_contestant_data(prob)
            print(f"  [已同步赛题] {prob}")
        sync_suite_docs(roster)
        print(f"\n同步完成（当前共 {len(roster['problems'])} 题）。")

    if ns.pack:
        print("\n正在重新导出 Final 选手工作区并执行纯净检查...", flush=True)
        run_pack()
    else:
        print("\n提示：运行 `python Final/organizer/pack_contestant.py --force` 以刷新 Final/contestant/。")


if __name__ == "__main__":
    main()
