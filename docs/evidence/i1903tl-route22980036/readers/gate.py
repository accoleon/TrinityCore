"""gate.py ARCHIVE: from the last kill of the second gather to The Hoardmonger's pull, per key: the offerings gathered, burnt and placed (Group.gate.use),
the route pulls opened, the stand reasons' seconds (Group.pull.stand_reason) and the boss's pull."""
from common import *
import collections
NAMES = {244941: "Berry Bush", 245638: "Salmon Pool", 245716: "Barrel of Apples", 245821: "Food Offering"}
SOURCE = {"Berry Bush", "Salmon Pool", "Barrel of Apples"}
SECOND = {"log-22980036": 16100, "blood": 1060}
for k, (label, run, inst, start, end) in KEYS.items():
    boss = c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and name='The Hoardmonger'", (run, inst)).fetchone()[0]
    if not boss: continue
    uses = [(sec(k, t), MEMBERS[g][2], NAMES.get(p.get("use_entry"), p.get("use_entry"))) for t, g, p in rows(k, "gate", "use", hi=boss) if p.get("result") == "used"]
    gathered = [t for t, g, p in rows(k, "pull", "chain", hi=boss) if p.get("chain") == SECOND[ROUTE[k]] and p.get("result") == "gathered"]
    done = [t for t, g, p in rows(k, "pull", "pull", hi=boss) if p.get("result") == "cleared" and gathered and t > gathered[-1]]
    print(f"== {label} {ROUTE[k]}: second gather's stand {sec(k, gathered[-1]):.0f} s, cleared {sec(k, done[0]):.0f} s, boss {sec(k, boss):.0f} s" if done else f"== {label}")
    for kind in ("gathered", "placed", "other"):
        print(f"   {kind}:", ", ".join(f"{s:.0f} s {SPEC[spec]} {what}" for s, spec, what in uses if (what in SOURCE and kind == "gathered") or (what == "Food Offering" and kind == "placed") or (what not in SOURCE and what != "Food Offering" and kind == "other")))
    if done:
        S, last = collections.Counter(), None
        for t, g, p in rows(k, "pull", "stand_reason", done[0], boss):
            if last: S[last[1]] += (t - last[0]) / 1000
            last = (t, p.get("reason"))
        if last: S[last[1]] += (boss - last[0]) / 1000
        print("   tank from the cleared gather to the boss:", ", ".join(f"{a} {b:.0f} s" for a, b in S.most_common(8)))
        print("   pulls:", "; ".join(f"{sec(k, t):.0f} s route pull {p.get('route_pull')}{' added' if p.get('added') else ''}" for t, g, p in rows(k, "pull", "route_pull", done[0], boss)))
