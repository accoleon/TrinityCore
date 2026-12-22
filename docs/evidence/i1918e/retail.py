"""Seconds from a death to the member's next cast in the cached retail logs of keystone MIN_KEY or more, by the way back.

usage: retail.py coverage | rows [--min-key 21]
Way back: `battle_res` (a resurrection cast at the member while the party still fights), `res_after` (out of combat), `release` (no
resurrection cast found and the next position is more than 40 yd from the death), `unknown` else. The cache only; nothing is fetched."""
import importlib.machinery, importlib.util, json, math, os, sys
root = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{root}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
from pathlib import Path


def runs(min_key):
    for p in sorted(Path(f"{root}/docs/reference/mplus").glob("*/*.json")):
        r = json.loads(p.read_text())
        if (r.get("mythic_level") or 0) >= min_key and (r.get("wcl") or {}).get("report"): yield p.stem, r


if __name__ == "__main__":
    C = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
    for rid, rec in runs(int(sys.argv[sys.argv.index("--min-key") + 1]) if "--min-key" in sys.argv else 21):
        try: r = mpc.resolve_ref(rid, C)
        except mpc.Fail as e: print(rid, "no log:", e); continue
        if sys.argv[1] == "coverage":
            cov = r.coverage(); span = (r.end_ms - r.start_ms) / 1000 if r.end_ms else 0
            kinds = {f"{a}/{b[:3]}": v for (a, b), v in cov.items()}
            extra = set()
            for n, q in r.pages.items():
                if "Resurrects" in q or "dataType: All" in q or "Deaths" in q or "CombatantInfo" in q: extra.add(q[:260].replace("\n", " "))
            print(rid, rec["mythic_level"], f"{span:.0f}s", {k: v[:3] for k, v in kinds.items()}, list(extra)[:2])
