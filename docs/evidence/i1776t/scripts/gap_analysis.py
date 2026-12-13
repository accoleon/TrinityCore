#!/usr/bin/env python3
"""The tactic planner's gaps on walking Restless Amani (261509), from the Group.controller.tactic_gap rows.

Rows of an Amani the snapshot leaves out (in_snapshot 0: no walk, it fights or stopped short) are counted apart.
A gap is one stretch an Amani walks free (no stun or root on it, no open tactic order naming it): the rows of one add
whose free_ms keeps growing; it ends when free_ms starts again from a smaller value or the rows stop. Its length is the
last row's free_ms (rows come every 2 s once the add has been free for 1 s, so a gap under ~1 s has no row).

Per side: the Amani on the floor (Server.log "steps onto the arena floor" in the instances of the rows), the gap
seconds per Amani, the gaps longer than 8 s, and the reason mix: per row, each agent's verdict (the closest test that
kept it from a link), pooled; the same restricted to the agents that hold an ability of a verb tried (the reasons
role and no_ability dropped); the rows with no verb tried (stun and root diminished, slowed, no displace rule).

Usage: gap_analysis.py <Server.log> <bots-events.sqlite> --since-ms MS [--until-ms MS] [--json out.json]
"""
import argparse
import json
import re
import sqlite3
from collections import Counter, defaultdict

FLOOR = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] Restless Amani Creature-\S+-261509-([0-9A-F]+) steps onto the arena floor")
WELL = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] Restless Amani Creature-\S+-261509-([0-9A-F]+) reached the Soulcoil Well at ([\d.]+)% health")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("db")
    ap.add_argument("--since-ms", type=int, required=True)
    ap.add_argument("--until-ms", type=int, default=1 << 62)
    ap.add_argument("--json")
    a = ap.parse_args()

    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    rows = con.execute(
        "SELECT t, payload FROM event WHERE subsystem='Group' AND feature='controller' AND type='tactic_gap' "
        "AND t > ? AND t < ? ORDER BY t", (a.since_ms, a.until_ms)).fetchall()
    gaps = []          # per gap: instance, add, start t, length ms, rows
    open_gap = {}
    standing = Counter()
    for t, payload in rows:
        p = json.loads(payload)
        # A live floor Amani the snapshot leaves out has no walk (its barrier broke and it fights, or it stopped short):
        # not a walking add, counted apart.
        if not p.get("in_snapshot"):
            standing[(p["instance"], p["add_guid"])] += 1
            continue
        key = (p["instance"], p["add_guid"])
        g = open_gap.get(key)
        if g and p["free_ms"] > g["free_ms"] and t - g["last_t"] < 4000:
            g["free_ms"] = p["free_ms"]
            g["last_t"] = t
            g["rows"].append(p)
        else:
            g = {"instance": p["instance"], "add": p["add_guid"], "start_t": t - p["free_ms"], "free_ms": p["free_ms"],
                 "last_t": t, "rows": [p]}
            open_gap[key] = g
            gaps.append(g)
    instances = sorted({g["instance"] for g in gaps} | {k[0] for k in standing})

    floor, wells = set(), []
    for line in open(a.log, errors="replace"):
        m = FLOOR.search(line)
        if m and int(m.group(2)) in instances:
            floor.add((int(m.group(2)), int(m.group(3), 16)))
        m = WELL.search(line)
        if m and int(m.group(2)) in instances:
            wells.append({"instance": int(m.group(2)), "add": int(m.group(3), 16), "t": float(m.group(1)),
                          "health_pct": float(m.group(4))})

    def mix(selected, active_only):
        c = Counter()
        n = 0
        for g in selected:
            for r in g["rows"]:
                n += 1
                for agent in r.get("agents", []):
                    if active_only and agent["why"] in ("role", "no_ability"):
                        continue
                    c[agent["why"]] += 1
        return n, c

    def no_verb(selected):
        return sum(1 for g in selected for r in g["rows"] if r.get("in_snapshot") and not r.get("verbs"))

    def outside(selected):
        return sum(1 for g in selected for r in g["rows"] if not r.get("in_snapshot"))

    long_gaps = [g for g in gaps if g["free_ms"] > 8000]
    total_s = sum(g["free_ms"] for g in gaps) / 1000.0
    out = {
        "instances": instances, "amani_floor": len(floor), "wells": wells, "rows": len(rows), "gaps": len(gaps),
        "gap_s_total": round(total_s, 1), "gap_s_per_amani": round(total_s / len(floor), 2) if floor else None,
        "gaps_over_8s": len(long_gaps), "standing_rows": sum(standing.values()), "standing_amani": len(standing), "gap_s_over_8s": round(sum(g["free_ms"] for g in long_gaps) / 1000.0, 1),
    }
    for name, sel in (("all", gaps), ("over_8s", long_gaps)):
        n, c = mix(sel, False)
        na, ca = mix(sel, True)
        out[f"mix_{name}"] = dict(c.most_common())
        out[f"mix_{name}_active"] = dict(ca.most_common())
        out[f"rows_{name}"] = n
        out[f"rows_{name}_no_verb"] = no_verb(sel)
        out[f"rows_{name}_outside_snapshot"] = outside(sel)
    # Per row: the reason that keeps the closest agent (the best verdict of the row) - what the add waited on.
    best_order = ["dead", "cannot_act", "role", "busy_own", "busy_other_kind", "no_ability", "displace_hold", "cooldown",
                  "out_of_reach", "missed_recently", "spell_dead", "retry_hold", "none"]
    for name, sel in (("all", gaps), ("over_8s", long_gaps)):
        c = Counter()
        for g in sel:
            for r in g["rows"]:
                if not r.get("in_snapshot"):
                    c["outside_snapshot"] += 1
                elif not r.get("agents"):
                    c["no_verb"] += 1
                else:
                    c[max((ag["why"] for ag in r["agents"]), key=best_order.index)] += 1
        out[f"closest_{name}"] = dict(c.most_common())
    out["long_gaps"] = [{
        "instance": g["instance"], "add": hex(g["add"]), "free_s": round(g["free_ms"] / 1000.0, 1),
        "health_pct_end": round(g["rows"][-1]["health_pct"], 1), "eta_ms_end": g["rows"][-1].get("eta_ms"),
        "dr_stun": g["rows"][-1].get("dr_stun"), "dr_root": g["rows"][-1].get("dr_root"), "verbs": g["rows"][-1].get("verbs"),
        "in_snapshot": g["rows"][-1].get("in_snapshot"), "mix": dict(Counter(ag["why"] for r in g["rows"] for ag in r.get("agents", [])
                                                                       if ag["why"] not in ("role", "no_ability")).most_common()),
    } for g in long_gaps]

    for k, v in out.items():
        if k != "long_gaps":
            print(f"{k}: {v}")
    print("long gaps:")
    for g in out["long_gaps"]:
        print(f"  {g}")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    main()
