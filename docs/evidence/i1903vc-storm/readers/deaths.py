"""deaths.py ARCHIVE: one block per member death to second CUT: killer, health over the last 6 s, damage by spell, what stood ready (own
defensives and others' externals as the death row reads them, Forbearance named), yards to the healer and the tank, the healer's casts of
the last 6 s and the heals it kept for a strike in the last 10 s."""
from common import *
import math
unit = {i: (n, e) for i, e, n in c.execute("select id,entry,name from unit")}
EXT = {6940: "Blessing of Sacrifice", 1022: "Blessing of Protection", 633: "Lay on Hands", 31821: "Aura Mastery", 2050: "Holy Word: Serenity", 47788: "Guardian Spirit"}
def pos(g, t):
    return c.execute("select x,y,z,hp from member_sample where guid=? and t between ? and ? order by t desc limit 1", (g, t - 4000, t)).fetchone()
def name(g):
    return SPEC.get(MEMBERS[g][2], MEMBERS[g][2]) if g in MEMBERS else g
for k, (label, run, inst, start, end) in KEYS.items():
    healer, tank = next(g for g in guids(k) if M_ROLE[g] == "healer"), next(g for g in guids(k) if M_ROLE[g] == "tank")
    bosses = c.execute("select begin_ms,ifnull(end_ms,begin_ms+400000),u.name from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and x.boss=1", (run, inst)).fetchall()
    for t, g, d in rows(k, "death", "died", hi=start + CUT * 1000):
        a = pos(g, t)
        def yd(o):
            b = pos(o, t)
            return "-" if g == o else f"{math.dist(a[:3], b[:3]) / 100:.0f} yd" if a and b else "?"
        taken = c.execute("select t,source,spell,health_removed,absorbed,killed from damage_taken where guid=? and run_id=? and t between ? and ? order by t", (g, run, t - 6000, t + 200)).fetchall()
        by = {}
        for r in taken:
            v = by.setdefault((unit.get(r[1], ("?",))[0], r[2]), [0, 0, 0]); v[0] += 1; v[1] += r[3] or 0; v[2] += r[4] or 0
        kill = next((r for r in reversed(taken) if r[5]), taken[-1] if taken else None)
        boss = next((n for b, e, n in bosses if b <= t <= e + 3000), "trash")
        print(f"== {label} {ROUTE[k]} {sec(k, t):.1f} s {name(g)} | {boss} | killer {d.get('killer_name')} | spell {spell(kill[2]) if kill else '?'} | max {d.get('bot_max_hp')} | to healer {yd(healer)} | to tank {yd(tank)}")
        hp = c.execute("select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t", (run, g, t - 6000, t)).fetchall()
        print("   health %: " + " ".join(f"{(x - t) / 1000:+.1f}:{100 * h / m:.0f}" for x, h, m in hp if m))
        print("   last 6 s (hits, health removed, absorbed): " + "; ".join(f"{s} {spell(i)} x{v[0]} {v[1]} a{v[2]}" for (s, i), v in sorted(by.items(), key=lambda x: -x[1][1])))
        ready = d.get("ready") or {}
        forb = c.execute("select t,what from member_aura where run_id=? and guid=? and spell=25771 and t between ? and ? order by t desc limit 1", (run, g, t - 30000, t)).fetchone()
        print("   own [spell, ready in ms]: " + ", ".join(f"{spell(s)} {'READY' if not r else str(r) + ' ms'}{' standing' if st else ''}" for s, r, st in ready.get("own", [])))
        print("   externals: " + ", ".join(f"{name(who)} {EXT.get(s, spell(s))} {'READY' if not r else str(r) + ' ms'}" for who, s, r in ready.get("externals", [])) + (f" | Forbearance row {(forb[0] - t) / 1000:.1f} s (what {forb[1]})" if forb else " | no Forbearance"))
        casts = []
        for et, ty, p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified','external_cast','cast_refused','blow_heal','dispel_cast') order by t", (run, healer, t - 6000, t)):
            p = json.loads(p)
            casts.append(f"{(et - t) / 1000:+.1f} {ty} {spell(p['spell']) if str(p.get('spell', '')).isdigit() else p.get('spell') or p.get('what')} {p.get('target', '')}")
        print("   healer casts: " + (" | ".join(casts[-10:]) or "none"))
        kept = [f"{(et - t) / 1000:+.1f} {spell(int(p['spell'])) if str(p['spell']).isdigit() else p['spell']}" for et, _, p in rows(k, "rotation", "cast", t - 10000, t, healer) if p.get("gate") == "strike_ahead"]
        print("   healer kept (strike_ahead, 10 s): " + (" | ".join(kept) or "none"))
        others = [p for _, _, p in rows(k, "rotation", "cast", t - 6000, t, healer) if p.get("what") == "not_cast" and p.get("gate") != "strike_ahead"]
        print("   healer other refusals (6 s): " + (", ".join(sorted({f"{p.get('gate')}:{p.get('spell')}" for p in others})) or "none"))
