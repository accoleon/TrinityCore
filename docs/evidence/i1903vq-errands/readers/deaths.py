"""deaths.py ARCHIVE: one block per member death to second CUT: first death or following one within 30 s, killer, killing spell,
maximum health, yards to the healer and the tank, the last 6 s of damage by spell, own defensives and others' externals as the death
row reads them, and the last defensive_hold / order / wait / refusal rows."""
from common import *
import math
unit = {i: (n, e) for i, e, n in c.execute("select id,entry,name from unit")}
EXT = {6940: "Blessing of Sacrifice", 1022: "Blessing of Protection", 633: "Lay on Hands", 31821: "Aura Mastery", 102342: "Ironbark"}
def pos(g, t):
    return c.execute("select x,y,z,hp from member_sample where guid=? and t between ? and ? order by t desc limit 1", (g, t - 4000, t)).fetchone()
for k, (label, run, inst, start, end) in KEYS.items():
    healer, tank = (guids(k, 65) + guids(k, 264))[0], (guids(k, 250) + guids(k, 104))[0]
    last = None
    for t, g, d in rows(k, "death", "died", hi=start + CUT * 1000):
        chain = "following" if last is not None and t - last <= 30000 else "FIRST"
        last = t
        a = pos(g, t)
        def yd(o):
            b = pos(o, t)
            return "-" if g == o else f"{math.dist(a[:3], b[:3]) / 100:.0f} yd" if a and b else "?"
        taken = c.execute("select t,source,spell,health_removed,absorbed,killed,max_hp,hp from damage_taken where guid=? and run_id=? and t between ? and ? order by t", (g, run, t - 6000, t + 200)).fetchall()
        by = {}
        for r in taken:
            key = (unit.get(r[1], ("?",))[0], r[2])
            v = by.setdefault(key, [0, 0, 0]); v[0] += 1; v[1] += r[3] or 0; v[2] += r[4] or 0
        kill = next((r for r in reversed(taken) if r[5]), taken[-1] if taken else None)
        print(f"== {label} {sec(k, t):.1f} s {chain} {MEMBERS[g][1]} {SPEC[MEMBERS[g][2]]} | killer {d['killer_name']} {d['killer_entry']} | spell {spell(kill[2]) if kill else '?'} | max health {d['bot_max_hp']} | to healer {yd(healer)} | to tank {yd(tank)}")
        print("   last 6 s (hits, health removed, absorbed): " + "; ".join(f"{s} {spell(i)} x{v[0]} {v[1]} a{v[2]}" for (s, i), v in sorted(by.items(), key=lambda x: -x[1][1])))
        ready = d.get("ready") or {}
        print("   own [spell, ready in ms]: " + ", ".join(f"{spell(s)} {'READY' if not r else str(r) + ' ms'}{' standing' if st else ''}" for s, r, st in ready.get("own", [])))
        print("   externals: " + ", ".join(f"{MEMBERS.get(who, (0, who, 0))[1]} {EXT.get(s, spell(s))} {'READY' if not r else str(r) + ' ms'}" for who, s, r in ready.get("externals", [])))
        for ht, _, h in rows(k, "controller", "defensive_hold", t - 30000, t, g)[-1:]:
            print(f"   last defensive_hold {sec(k, ht):.1f} s: held={h.get('held')!r} why={h.get('why')} hp {h.get('hp_pct', 0):.0f}% ahead {h.get('ahead_pct', 0):.0f}% ready {h.get('ready')}")
        mine = []
        for feature, kind in (("rotation", "defensive_order"), ("rotation", "cast_refused"), ("rotation", "external_cast"), ("controller", "external_wait"), ("timeline", "external_release")):
            for et, eg, p in rows(k, feature, kind, t - 10000, t):
                about = eg == g or p.get("target") == MEMBERS[g][1] or p.get("target_guid") == g
                if about and (kind != "cast_refused" or str(p.get("spell", 0)).split()[0] in map(str, EXT) or eg == g):
                    mine.append(f"{sec(k, et):.1f} {kind} by {MEMBERS.get(eg, (0, eg, 0))[1]} " + " ".join(f"{x}={p[x]}" for x in ("spell", "why", "need", "result", "projected_pct") if x in p))
        print("   rows of the last 10 s: " + (" | ".join(mine[-8:]) or "none"))
