"""Measure the released worker's process on real init and large public-shape frames."""
import ctypes
import argparse
from ctypes import wintypes
from contextlib import ExitStack
from copy import deepcopy
import hashlib
import json
from itertools import product
from pathlib import Path
import sys

sys.path.insert(0, str(Path("runtime/pkg").resolve()))
from rift_era.engine.catalog import Catalog
from rift_era.engine.dev_seats import DevProcess, materialized
from rift_era.engine.determinism import primitive
from rift_era.engine.driver import economic_development_init
from rift_era.engine.economy import Economy
from rift_era.engine.initialization import initialize
from rift_era.engine.ipc import StrategySession, downstream_pages
from rift_era.engine.match import match_economy
from rift_era.engine.world import generate_candidate


class MemoryCounters(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("PageFaultCount", wintypes.DWORD)] + [
        (name, ctypes.c_size_t) for name in ("PeakWorkingSetSize", "WorkingSetSize",
        "QuotaPeakPagedPoolUsage", "QuotaPagedPoolUsage", "QuotaPeakNonPagedPoolUsage",
        "QuotaNonPagedPoolUsage", "PagefileUsage", "PeakPagefileUsage", "PrivateUsage")]


def child_memory(process):
    data = MemoryCounters()
    data.cb = ctypes.sizeof(data)
    ok = ctypes.windll.psapi.GetProcessMemoryInfo(wintypes.HANDLE(int(process._handle)),
                                                  ctypes.byref(data), data.cb)
    if not ok:
        raise ctypes.WinError()
    return data.PeakWorkingSetSize, data.PeakPagefileUsage


def large_frame(opening, catalog):
    obs = deepcopy(opening)
    facilities = {lid: f for f in obs["facilities"] for lid in f["line_ids"]}
    templates = {l["recipe"]: (facilities[l["id"]], l) for l in obs["lines"] if l["recipe"]}
    examples = list(templates.values())
    obs["facilities"], obs["lines"] = [], []
    cap = catalog["runtime_rules"]["limits"]
    for i in range(cap["facilities_per_nation"]):
        source, line = examples[i % len(examples)]
        fid = f"stress-facility-{i:03}"
        lids = [fid+"/line", fid+"/line1"]
        obs["facilities"].append(deepcopy(source) | {"id":fid, "profile_id":"S4", "line_ids":lids})
        for lid in lids:
            obs["lines"].append(deepcopy(line) | {"id":lid})
    source_mines = obs["mines"]
    obs["mines"] = [deepcopy(source_mines[i % len(source_mines)]) |
                    {"id":f"stress-mine-{i}", "deposit_id":f"deposit-{i}"} for i in range(cap["mines_per_nation"])]
    obs["research"]["focus"] = {}
    obs["research"]["validation"] = []
    return obs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--archive",default="../submissions/rift_era.zip")
    parser.add_argument("--dense",action="store_true")
    parser.add_argument("--out",default="results/estuary_final_resources.json")
    args = parser.parse_args()
    archive = Path(args.archive).resolve()
    cat = Catalog()
    engine = match_economy(cat,initialize(cat,generate_candidate(17)),total_ticks=28800,fingerprint_each_tick=False)
    init = primitive(economic_development_init(Economy(engine.state),"n0",engine.clock))
    obs = large_frame(init["initial_observation"],init["catalog"])
    def encoded(x):
        return json.dumps(x,ensure_ascii=False,separators=(",",":")).encode("utf8")
    if args.dense:
        # Fill the real ownership-report schema with distinct locations, goods
        # and economic titles. This fixture measures decoding, not match score.
        rows = []
        obs["inventory_economic_titles_nmU"] = rows
        size = len(encoded(obs))
        goods = [g["id"] for g in init["catalog"]["industry"]["goods"] if g["kind"]=="inventory"]
        companies = ("treasury","corp:materials","corp:mining","corp:manufacturing")
        for hub,good,owner,company in product(init["map"]["hubs"],goods,range(8),companies):
            row = [hub,"available",good,"n"+str(owner),company,173501]
            size += len(encoded(row))+1
            if size > 15*1024**2:
                break
            rows.append(row)
    with ExitStack() as stack:
        folder = stack.enter_context(materialized(archive,stack))
        managed = DevProcess(folder)
        stack.callback(managed.close)
        session = stack.enter_context(StrategySession(managed))
        startup = session.initialize(init)
        assert startup.status == "ready" and not startup.errors and not startup.custodial
        times = []
        orders = []
        for window in range(4 if args.dense else 24):
            obs.update(type="obs",window=window,tick=5*window,cycle=window//2)
            decision = session.decide(obs)
            assert not decision.errors and not decision.custodial and decision.status == "orders", decision
            assert 0 <= len(decision.orders) <= 256
            orders.append(len(decision.orders))
            times.append(decision.think_ns)
        ws, private = child_memory(managed.process)
        assert max(ws,private) < 1024**3
    stats = {"release_sha256":hashlib.sha256(archive.read_bytes()).hexdigest(),
             "kind":"Windows worker resource stress, synthetic entity counts, genuine init and SDK transport",
             "facilities":len(obs["facilities"]),"lines":len(obs["lines"]),"mines":len(obs["mines"]),
             "windows":len(times),"wire_bytes_per_frame":sum(map(len,downstream_pages(obs))),
             "raw_json_bytes":len(encoded(obs)),
             "peak_working_set_bytes":ws,"peak_committed_private_bytes":private,"memory_limit_bytes":1024**3,
             "max_window_think_ms":max(times)/1e6,"mean_window_think_ms":sum(times)/len(times)/1e6,
             "startup_think_ms":startup.think_ns/1e6,"max_orders":max(orders)}
    Path(args.out).write_text(json.dumps(stats,indent=2),encoding="utf8")
    print(json.dumps(stats))


if __name__ == "__main__":
    main()
