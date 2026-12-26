"""changes.py ARCHIVE: per key, what the landed changes did: Volatile Totems (life, tank and healer share of the damage on them),
externals a minute and saves refused, stands over 45 s without a blow, seconds the healer is over 40 yd from the fighting tank,
Blood Fury casts."""
from common import *
import math, statistics, collections
TOTEM = 272074
T = collections.Counter()
lives_all, waits_all, D = [], collections.Counter(), collections.Counter()
for k, (label, run, inst, start, end) in KEYS.items():
    healer, tank = guids(k, 65)[0], guids(k, 250)[0]
    minutes = (end - start) / 60000
    # totems
    lives, dealt = [], collections.Counter()
    for unit, b, e, by in c.execute("select cc.unit,cc.begin_ms,cc.end_ms,cc.end_by from creature_combat cc join unit u on u.id=cc.unit where u.entry=? and cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ?", (TOTEM, run, inst, start, end)):
        lives.append(((e or end) - b) / 1000)
        for g, a in c.execute("select guid,sum(amount) from damage_done where target=? and run_id=? group by guid", (unit, run)):
            who = MEMBERS.get(g)
            dealt[SPEC[who[2]] if who else "other"] += a
    total = sum(dealt.values()) or 1
    lives_all += lives
    D.update(dealt)
    # externals
    # casts by their effect: the aura Blessing of Sacrifice puts on another member, the one heal of Lay on Hands
    n = {6940: c.execute("select count(*) from member_aura where spell=6940 and what=0 and caster is not null and run_id=? and instance_id=? and t between ? and ?", (run, inst, start, end)).fetchone()[0],
         633: c.execute(f"select count(*) from heal_done where spell=633 and run_id=? and t between ? and ? and guid in ({','.join(map(str, guids(k)))})", (run, start, end)).fetchone()[0]}
    wait = collections.Counter(p.get("why") for t, g, p in rows(k, "controller", "external_wait"))
    waits_all += wait
    refused = collections.Counter((p.get("spell"), p.get("result", p.get("why"))) for t, g, p in rows(k, "rotation", "cast_refused") if str(p.get("spell")).split()[0] in ("6940", "633"))
    # stands without a blow
    b = [start] + blows(k) + [end]
    stands = []
    for a, z in zip(b, b[1:]):
        if z - a > 45000:
            xy = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by t", (tank, a, z)).fetchall()
            yards = sum(math.dist(p, q) for p, q in zip(xy, xy[1:])) / 100
            reasons = collections.Counter(p.get("reason") for t, g, p in rows(k, "pull", "stand_reason", a, z))
            stands.append(f"{sec(k, a):.0f}-{sec(k, z):.0f} s (tank walked {yards:.0f} yd, reasons {dict(reasons)})")
    # healer far from the fighting tank
    h = {t: (x, y, z, f) for t, x, y, z, f in c.execute("select t,x,y,z,flags from member_sample where guid=? and t between ? and ?", (healer, start, end))}
    far, fighting = [], 0
    for t, x, y, z, f in c.execute("select t,x,y,z,flags from member_sample where guid=? and t between ? and ? order by t", (tank, start, end)):
        if f & 5 != 5 or t not in h or not h[t][3] & 1:
            continue
        fighting += 1
        if math.dist((x, y, z), h[t][:3]) > 4000:
            far.append(t)
    far_s = len(far) * 0.5
    far_sp = [f"{sec(k, a):.0f}-{sec(k, z):.0f}" for a, z in spans(far, 1500) if z - a >= 3000]
    fury = len([1 for t, g, p in rows(k, "cooldown", "cast") if p.get("spell") == 33697])
    print(f"{label}: totems {len(lives)} life median {statistics.median(lives) if lives else 0:.1f} s longest {max(lives, default=0):.1f} s; damage on them: " + ", ".join(f"{s} {100 * v / total:.0f}%" for s, v in dealt.most_common()))
    print(f"    Blessing of Sacrifice {n[6940]} ({n[6940] / minutes:.3f}/min), Lay on Hands {n[633]} ({n[633] / minutes:.3f}/min); external_wait {dict(wait)}; refused {dict(refused)}")
    print(f"    healer over 40 yd from the fighting tank {far_s:.0f} s of {fighting * 0.5:.0f} s; spans of 3 s and more: {far_sp}")
    print(f"    over 45 s without a blow: {stands or 'none'}")
    print(f"    Blood Fury casts {fury}")
    T.update({"keys": 1, "far": far_s, "stands": len(stands), "bosac": n[6940], "loh": n[633], "min": minutes, "totems": len(lives)})
print(f"ALL: {T['keys']} keys; healer far {T['far']:.0f} s; stands over 45 s {T['stands']}; Blessing of Sacrifice {T['bosac'] / T['min']:.3f}/min, Lay on Hands {T['loh'] / T['min']:.3f}/min; totems {T['totems']} median life {statistics.median(lives_all) if lives_all else 0:.1f} s; external_wait {dict(waits_all)}; damage on totems: " + ", ".join(f"{x} {100 * v / sum(D.values()):.0f}%" for x, v in D.most_common()))
