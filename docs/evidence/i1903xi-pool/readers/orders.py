"""orders.py ARCHIVE: every defensive order of the wave by its last state, and one line for each that never fired or was held: seconds, member, spell,
the rows that held it, how long until it fired or ended, whether Forbearance (Lay on Hands, a blessing) came before it, the member's death within 10 s"""
from common import *
from collections import Counter
FORB = {633, 642, 1022, 204018}
tally = Counter(); held_n = Counter()
for k, (label, run, inst, start, end) in KEYS.items():
    orders = {}
    for t, g, p in rows(k, "controller", "order"):
        if p.get("kind") == "defensive":
            orders.setdefault(p["order_id"], []).append((t, g, p))
    held = {}
    for t, g, p in rows(k, "rotation", "defensive_order"):
        if p.get("what") == "held":
            held.setdefault(p["order_id"], []).append((t, p["why"], p.get("result", 0)))
    deaths = [(t, g) for t, g, _ in rows(k, "death", "died")]
    bars = [(t, g, p.get("target")) for t, g, p in rows(k, "rotation", "full_heal") if p.get("what") == "cast"]
    for i, seen in orders.items():
        t0, g, p0 = seen[0]
        last = seen[-1][2]
        states = [s[2]["state"] for s in seen]
        fired = next((s[0] for s in seen if s[2]["state"] == "fired"), None)
        end_state = "fired" if fired else f"{last['state']}:{last.get('reason', '')}"
        tally[end_state] += 1
        h = held.get(i, [])
        for why in {x[1] for x in h}: held_n[(why, "fired" if fired else "unfired")] += 1
        died = [round((t - seen[-1][0]) / 1000, 1) for t, dg in deaths if dg == g and 0 <= t - t0 <= 10000]
        name = MEMBERS[g][1]
        bar = [f"633 {(t - t0) / 1000:+.2f}" for t, _, target in bars if target == name and -60000 <= t - t0 <= 5000]
        if h or not fired:
            print(f"{label} {sec(k, t0):.1f} {SPEC[MEMBERS[g][2]]} {last.get('spell_name')} {last.get('spell')} {'>'.join(states)} {last.get('reason', '')} land_in {p0.get('land_in_ms')} "
                  f"held {[(x[1], x[2], round((x[0] - t0) / 1000, 2)) for x in h]} {'fired after ' + str(round((fired - t0) / 1000, 2)) if fired else 'ended after ' + str(round((seen[-1][0] - t0) / 1000, 2))}"
                  f"{' full heal ' + str(bar) if bar else ''}{' DIED ' + str(died) if died else ''}")
print("orders", dict(tally)); print("held", {f"{a}/{b}": n for (a, b), n in held_n.items()})
