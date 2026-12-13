#!/usr/bin/env python3
"""Pooled acceptance table of two builds from cd_pulls.py JSON files.

usage: compare.py --base b_wave1.json,b_wave2.json --after a_wave1.json,a_wave2.json"""
import argparse, json, statistics
VF = 1294605
def med(v):
    v = [x for x in v if x is not None]
    return round(statistics.median(v), 1) if v else None
def load(paths):
    waves = [json.load(open(p)) for p in paths.split(",")]
    return waves
def row(waves, boss):
    ps = [p for w in waves for p in w if p["boss"] == boss]
    wins = [x for p in ps for x in p["windows"]]
    nvf = [x for x in wins if x["driver"] != VF]
    kills = [p for p in ps if p["result"] == "kill"]
    own = sum(1 for p in kills for c in p["cooldowns"] if c["lane"] == "group" and c["how"] == "own")
    ordered = sum(1 for p in kills for c in p["cooldowns"] if c["lane"] == "group" and c["how"] == "ordered")
    states = {}
    for p in ps:
        for k, v in p["order_states"].items():
            if k.startswith("group_cooldown"):
                states[k] = states.get(k, 0) + v
    outcomes = {}
    for p in ps:
        for k, v in p["plan_outcomes"].items():
            outcomes[k] = outcomes.get(k, 0) + v
    return {
        "pulls": len(ps), "kills": len(kills), "kill_median": med([p["duration_s"] for p in kills]),
        "windows": len(wins), "covered": sum(1 for x in wins if x["group_cooldowns"] >= 1),
        "covered_pct": round(100.0 * sum(1 for x in wins if x["group_cooldowns"] >= 1) / len(wins), 1) if wins else 0,
        "two_plus": sum(1 for x in wins if x["group_cooldowns"] >= 2), "low_median": med([x["low_pct"] for x in wins]),
        "windows_nvf": len(nvf), "covered_nvf": sum(1 for x in nvf if x["group_cooldowns"] >= 1),
        "covered_nvf_pct": round(100.0 * sum(1 for x in nvf if x["group_cooldowns"] >= 1) / len(nvf), 1) if nvf else 0,
        "low_median_nvf": med([x["low_pct"] for x in nvf]),
        "vf_windows": len(wins) - len(nvf), "vf_covered": sum(1 for x in wins if x["driver"] == VF and x["group_cooldowns"] >= 1),
        "deaths": sum(p["deaths"] for p in ps), "vf_deaths": sum(p["deaths_vile_flood"] for p in ps),
        "tank_low": med([p["tank_low_pct"] for p in ps]), "tank_low_waves": [med([p["tank_low_pct"] for p in w if p["boss"] == boss]) for w in waves],
        "nontank_low": med([p["nontank_low_pct"] for p in ps]), "nontank_low_waves": [med([p["nontank_low_pct"] for p in w if p["boss"] == boss]) for w in waves],
        "own": own, "ordered": ordered, "order_states": states, "plan_rows": sum(len(p["plan_rows"]) for p in ps), "plan_outcomes": outcomes,
        "no_outcome_entries": sum(len(p["plan_no_outcome"]) for p in ps), "missed_no_outcome": sum(len(p["no_outcome_orders"]) for p in ps),
    }
ap = argparse.ArgumentParser(); ap.add_argument("--base"); ap.add_argument("--after"); a = ap.parse_args()
B, A = load(a.base), load(a.after)
res = {}
for boss in ("Nek'zali", "Twin Fangs"):
    b, x = row(B, boss), row(A, boss)
    res[boss] = {"b10": b, "a10": x}
    print(f"## {boss}")
    for k in b:
        print(f"  {k}: b10 {b[k]} | a10 {x[k]}")
    lowkey = "low_median_nvf" if boss == "Twin Fangs" else "low_median"
    checks = {
        "covered share higher": x["covered_pct"] > b["covered_pct"],
        "windows with >=2 == 0": x["two_plus"] == 0,
        f"{lowkey} higher": (x[lowkey] or 0) > (b[lowkey] or 0),
        "deaths excl. Vile Flood no higher": x["deaths"] <= b["deaths"],
        "kills 10/10 both": b["kills"] == b["pulls"] == 10 and x["kills"] == x["pulls"] == 10,
        "tank low >= b10 - 3": x["tank_low"] is not None and b["tank_low"] is not None and x["tank_low"] >= b["tank_low"] - 3,
        "non-tank low >= b10 - 3": x["nontank_low"] is not None and b["nontank_low"] is not None and x["nontank_low"] >= b["nontank_low"] - 3,
        "plan rows all reached an outcome, 0 missed{no_outcome}": x["no_outcome_entries"] == 0 and x["missed_no_outcome"] == 0,
    }
    for k, v in checks.items():
        print(f"  CHECK {k}: {'PASS' if v else 'FAIL'}")
    res[boss]["checks"] = checks
print("ALL", "PASS" if all(all(r["checks"].values()) for r in res.values()) else "FAIL")
