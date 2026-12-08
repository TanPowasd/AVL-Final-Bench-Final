"""Create frozen, single-factor development builds from an archived strategy."""
import argparse
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
AGENTS = ROOT / "agents" / "submissions"


def build(source, tag, changes):
    with zipfile.ZipFile(AGENTS / (source + ".zip")) as z:
        code = {key: z.read(key).decode("utf-8") for key in z.namelist()}

    def change(name, old, new):
        if code[name].count(old) != 1:
            raise ValueError((name, old))
        code[name] = code[name].replace(old, new)

    for variant in changes:
        if variant == "compact":
            change("science.py", "(.011, .012, .010, .004)", "(.023, .026, .020, .006)")
        elif variant == "lean":
            change("market.py", "desired = 1024", "desired = 512")
            change("market.py", "o[\"eq\"] > .938", "o[\"eq\"] > .981")
            change("market.py", "o[\"eq\"] / .93", "o[\"eq\"] / .975")
            change("market.py", ".46 if t < 17500 else .58", ".30 if t < 17500 else .35")
            change("market.py", "(cash - 64) / 6600", "(cash - 88) / 9800")
            change("market.py", "min(64000, 17800 + max(0., cash - 120) * 34)", "min(45500, 13900 + max(0., cash - 130) * 24)")
        elif variant == "staged":
            change("main.py", "(1050, 4370, 9400, 16600)", "(740, 2310, 5320, 10000, 16450)")
            change("main.py", "k == 3 and len(self.deadlines) == 5", "k == len(self.deadlines) - 2 and len(self.deadlines) >= 5")
        elif variant == "long_first":
            change("main.py", "(1050, 4370, 9400, 16600)", "(1580, 4950, 9880, 16450)")
        elif variant == "sizing":
            change("science.py", "(.011, .012, .010, .004)", "(.015, .016, .011, .0015)")
            change("science.py", "range(-5, 6)", "range(-7, 9) if stage == 3 else range(-6, 7)")
        elif variant == "long_run":
            change("main.py", "(1050, 4370, 8950, 13600)", "(1050, 4370, 12800)")
            change("main.py", "k == 3 and len(self.deadlines) == 5", "k == 2 and len(self.deadlines) == 4")
        elif variant == "earlier_sales":
            change("main.py", "min(2260, int(self.end * .09))", "min(3980, int(self.end * .155))")
        elif variant == "frontier":
            change("main.py", "(1050, 4370, 9400, 16600)", "(1050, 4370, 12800)")
            change("main.py", "k == 3 and len(self.deadlines) == 5", "k == 2 and len(self.deadlines) == 4")
        elif variant == "earlier":
            change("main.py", "(1050, 4370, 9400, 16600)", "(1050, 4370, 8950, 13600)")
        elif variant == "cash":
            change("market.py", "o[\"eq\"] > .938", "o[\"eq\"] > .979")
            change("market.py", "o[\"eq\"] / .93", "o[\"eq\"] / .973")
        elif variant == "investment":
            change("market.py", "desired = 1024", "desired = 512")
            change("market.py", "min(4600, max(2800, service_raw))", "min(6800, max(4200, service_raw))")
            change("market.py", "8700 + max(0., cash - 80) * 34", "13800 + max(0., cash - 80) * 40")
            change("market.py", "17800 + max(0., cash - 120) * 34", "23500 + max(0., cash - 120) * 42")
            change("market.py", "reserve_cash = 96 if t < 2300 else (52 if t < 5200 else 60 + 30 * min(1, t / 15000))", "reserve_cash = 76 if t < 2300 else (45 if t < 5200 else 55 + 25 * min(1, t / 15000))")
            change("market.py", "bid = offer[\"reserve\"] * (1.82 if t < 6500 else 1.96)", """# Pay a premium for scarce new generations when capacity is short.
        shippable = [m for m, g in self.g.items() if g["launch_q"] * 2190 <= t +
                     (2190 if g["launch_q"] >= 3 and "early_supply" in self.my["tech"] else 0)]
        if self.power(best_m) < .64 * max(self.power(m) for m in shippable):
            return
        shortfall = max(0., 1 - raw / desired)
        bid = offer["reserve"] * (1.52 + .51 * shortfall + .12 * min(1., cash / 400))""")
        else:
            raise ValueError(variant)
    out = AGENTS / tag
    out.mkdir(exist_ok=True)
    for name, s in code.items():
        (out / name).write_text(s, encoding="utf-8", newline="\n")
    subprocess.run([sys.executable, "-B", str(ROOT / "scripts" / "make_submission.py"),
                    str(out), "--out", str(AGENTS / (tag + ".zip"))], check=True, cwd=ROOT)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("tag")
    ap.add_argument("changes", nargs="+")
    args = ap.parse_args()
    build(args.source, args.tag, args.changes)
