"""Per-pull tank metrics from a `telemetry TARGET timeline BOT --json` dump."""
import json, sys, re, math
from datetime import datetime

def ts(t):
    return datetime.strptime("2026-" + t, "%Y-%m-%d %H:%M:%S.%f").timestamp()

def main(path, bot, boss_start, boss_end):
    rows = json.load(open(path))
    b0, b1 = ts(boss_start), ts(boss_end)
    pulls = []  # (start_t, label)
    for x in rows:
        if x["event"] == "Group.pull.pull" and x["payload"].get("result") == "pulling":
            pulls.append((ts(x["time"]), "pull %s %s" % (x["payload"].get("pull_n"), x["payload"].get("name"))))
    pulls.sort()
    def seg(t):
        if b0 <= t <= b1:
            return "BOSS Nek'zali"
        lab = None
        for s, l in pulls:
            if s <= t + 0.05:
                lab = l
        if lab and t > b1:
            lab = lab
        return lab or "pre"
    stats = {}
    def S(k):
        return stats.setdefault(k, dict(combat_s=0.0, out_s=0.0, stand_range_s=0.0, mf_range=0, mf_all=0, swings=0, mangle=0, thrash=0, top=0, assist=0, notcoming=0, loose=0))
    last = None  # (t, x, y, in_range_cast)
    for x in rows:
        t = ts(x["time"]); e = x["event"]; p = x["payload"] or {}
        k = seg(t); st = S(k)
        if e == "Combat.spacing.out_of_melee" and p.get("what") == "summary":
            st["combat_s"] += p.get("combat_s", 0); st["out_s"] += p.get("out_s", 0)
        elif e == "Combat.rotation.cast_verified":
            sp = p.get("spell"); d = p.get("cast_distance") or 0
            if sp == 8921:
                st["mf_all"] += 1
                if d > 8: st["mf_range"] += 1
            if sp == 33917: st["mangle"] += 1
            if sp == 77758: st["thrash"] += 1
            # standing at range: consecutive ranged casts on the same spot
            if d > 8 and p.get("target_entry"):
                if last and t - last[0] < 2.5 and math.hypot(x["x"] - last[1], x["y"] - last[2]) < 0.5:
                    st["stand_range_s"] += t - last[0]
                last = (t, x["x"], x["y"])
            elif p.get("target_entry"):
                last = None
        elif e == "Combat.damage.white":
            st["swings"] += 1
        elif e == "Combat.target.assist" and p.get("what") == "attack":
            m = re.search(r"of top [0-9.]+ \('([^']+)', ([0-9.]+)%\)", p.get("reason", ""))
            if "(loose)" in p.get("reason", ""):
                st["loose"] += 1
            if m:
                st["assist"] += 1
                if m.group(1) == bot: st["top"] += 1
        elif e == "Group.pull.hold_spot" and p.get("result") == "not_coming":
            st["notcoming"] += 1
    keys = [k for k in stats if stats[k]["combat_s"] > 0 or stats[k]["mf_all"]]
    def line(k, st):
        m = st["combat_s"] / 60 or 1e-9
        return "%-34s combat %6.1fs out_of_melee %5.1fs (%3.0f%%) standing_at_range %5.1fs moonfire_range %3d/%3d swings/min %5.1f mangle/min %4.1f thrash/min %4.1f loose_mobs/min %4.1f not_coming %d" % (
            k[:34], st["combat_s"], st["out_s"], 100 * st["out_s"] / (st["combat_s"] or 1e-9), st["stand_range_s"], st["mf_range"], st["mf_all"],
            st["swings"] / m, st["mangle"] / m, st["thrash"] / m, st["loose"] / m, st["notcoming"])
    tot = {"trash": S("__trash"), "boss": S("__boss")}
    for k in keys:
        if k.startswith("__"): continue
        print(line(k, stats[k]))
        agg = tot["boss"] if k.startswith("BOSS") else tot["trash"]
        for f, v in stats[k].items(): agg[f] += v
    print(line("ALL TRASH", tot["trash"]))
    print(line("ALL BOSS", tot["boss"]))

if __name__ == "__main__":
    main(*sys.argv[1:5])
