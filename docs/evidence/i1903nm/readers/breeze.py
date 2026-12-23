"""breeze.py PICKLES [SPELL ENTRY]: each open cast bar of SPELL (Healing Breeze 1297696) of ENTRY: when, which cast of its caster, seconds since the caster's previous one, health gained, how it ended,
the kick orders on it, why a kicker was passed over, and for a cast that healed the interrupts the party spent in the 15 s before with the cast each hit."""
import sys, os, pickle, collections as C, statistics as st
W = sys.argv[1]; HB = int(sys.argv[2]) if len(sys.argv) > 2 else 1297696; ENT = int(sys.argv[3]) if len(sys.argv) > 3 else 241814
tot = C.Counter(); gaps = []; first = []; seen = {}
for fn in sorted(os.listdir(W)):
    P = pickle.load(open(f"{W}/{fn}", "rb")); s = P["s"]; mem = P["mem"]; ev = P["ev"]
    begin = [e for e in ev if e[3] == "enemy_cast_begin" and e[4]["spell"] == HB]
    heal = [e for e in ev if e[3] == "enemy_heal" and e[4]["spell"] == HB]
    out = {}
    for e in ev:
        if e[3] == "interrupt_outcome": out.setdefault(e[4].get("cast"), (e[0], mem.get(e[1], "?"), e[4]))
    died = {}
    for e in ev:
        if e[3] == "done" and e[2] == "damage" and e[4].get("killed"): died[e[4]["target_guid"]] = e[0]
    eng = {}
    for e in ev:
        if e[2] == "pull" and e[3] == "engaged": eng.setdefault(e[4].get("guid"), e[0])
    last = {}; print(f"== {s} +{P['lv']}: casts begun {len(begin)}")
    for e in begin:
        t, d = e[0], e[4]; g = d["caster_guid"]; c = d["cast_id"]; end = t + d["cast_ms"] / 1000
        gain = sum(h[4]["gain"] for h in heal if h[4]["caster_guid"] == g and end - .3 <= h[0] <= end + 9) / 1e6; n = len({round(h[0]) for h in heal if h[4]["caster_guid"] == g and end - .3 <= h[0] <= end + 9})
        o = out.get(c); how = ("kick %s +%.1f" % (o[1], o[0] - t)) if o and o[2]["result"] == "interrupted" else "healed" if gain > 0 else "died" if g in died and died[g] <= end + .3 else "stopped"
        tot[how.split()[0]] += 1; gap = t - last[g] if g in last else None; last[g] = t
        if gap: gaps.append(gap)
        elif g in eng: first.append(t - eng[g])
        orders = [(round(x[0] - t, 1), x[4]["bot"][:4], x[4]["state"], x[4].get("reason")) for x in ev if x[3] == "order" and x[4].get("kind") == "kick" and x[4].get("cast_id") == c and x[4]["state"] != "accepted"]
        why = [x[4]["why"] for x in ev if x[3] == "kick_unassigned" and x[4]["cast_id"] == c][:1]
        print(f"{t:7.1f} guid {g} gap {'%.1f' % gap if gap else '-':>5} {how:28} ticks {n} gain {gain:5.1f}" + (f" orders {orders}" if how in ("healed", "stopped") else "") + (f" why {why}" if why and how in ("healed", "stopped") else ""))
        if how == "healed":
            for x in ev:
                if x[3] == "interrupt_outcome" and t - 15 <= x[0] <= end + 6: print(f"           {x[0] - t:+5.1f} {mem.get(x[1], '?'):11} {x[4]['kick_spell']} on {x[4]['victim_entry']}:{x[4]['spell']} {x[4]['result']}")
                if x[3] in ("stop_order", "loose_stop") and t - 15 <= x[0] <= end + 6: print(f"           {x[0] - t:+5.1f} {x[3]} {x[4].get('bot', '')} {x[4]['spell']} covers {x[4]['covers']} {x[4].get('casts', x[4].get('entries'))}")
print("total", dict(tot), "gap between two casts of one caster: median %.1f p10 %.1f p90 %.1f n %d" % (st.median(gaps), *[sorted(gaps)[int(len(gaps) * q)] for q in (.1, .9)], len(gaps)), "| first cast after its first hit: median %.1f n %d" % (st.median(first or [0]), len(first)))
