#!/usr/bin/env python3
"""pulls.py FULLDB RUN: every boss pull: party, level, key second, length, result, the boss's health left, damage a second of the four others and the tank
in the first 60 s, Bloodlust (aura 2825 cast within the pull), first death (second, member, killing spell) and which of the raid cooldowns were
cast in the 8 s before it, and what each member lost to the last 5 s before its death in shares of its maximum health."""
import sqlite3, sys, json, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running": K.setdefault(d["instance_id"], (n[g][-2:], d["level"], t))
CD = {98008: "SpiritLink", 108280: "HealingTide", 97462: "RallyingCry", 114052: "Ascendance"}; S = {1235125: "Hearty Bellow", 1234681: "Ravenous Bellow", 1234734: "Spoiled Supplies", 1234846: "Toxic Spores", 1235129: "Bonespike Slam", 1241214: "Earth Bolt"}
print("| party | boss | key s | length | result | boss left % | k/s 0-60 s | Bloodlust | first death | raid cooldowns in the 8 s before / in the pull |\n|" + "---|" * 10)
for i, inst, nm, o, z, r in c.execute("select id,instance_id,name,opened_ms,ended_ms,result from encounter where run_id=? order by instance_id,opened_ms", (R,)).fetchall():
    if inst not in K: continue
    s, lv, t0 = K[inst]; G = [g for g, x in n.items() if x[-2:] == s and x[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed")]; q = ",".join(map(str, G)); z = z or c.execute("select max(t) from event").fetchone()[0]
    hp = c.execute("select max_health,health_end from encounter_target where encounter=? and name=?", (i, nm)).fetchone()
    dm = c.execute(f"select sum(json_extract(payload,'$.amount')) from event where guid in ({q}) and feature='damage' and type='done' and t between ? and ?", (o, o + 60000)).fetchone()[0] or 0
    cast = [(t, json.loads(p).get("spell")) for t, p in c.execute(f"select t,payload from event where guid in ({q}) and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?", (o - 3000, z))]
    bl = [f"{(t - o) / 1000:.0f}" for t, in c.execute(f"select t from event where guid in ({q}) and type='keystone_lust' and t between ? and ?", (o - 5000, z))]
    de = c.execute(f"select t,guid,payload from event where guid in ({q}) and feature='death' and type='died' and t between ? and ? order by t limit 1", (o, z + 500)).fetchone(); fd = "-"; w = "-"
    if de:
        t, g, p = de; L = collections.Counter()
        for sp, a in c.execute("select json_extract(payload,'$.spell'),json_extract(payload,'$.health_removed') from event where guid=? and feature='damage' and type='taken' and t between ? and ?", (g, t - 5000, t + 50)): L[sp] += a or 0
        mx = json.loads(p).get("bot_max_hp") or 1
        fd = f"{(t - o) / 1000:.0f} s {n[g][:4]}: " + ", ".join(f"{S.get(k, 'melee' if k == 0 else k)} {100 * v / mx:.0f}%" for k, v in L.most_common(3))
        w = " ".join(CD[x] for a, x in cast if x in CD and t - 8000 <= a <= t) or "none"
    al = collections.Counter(CD[x] for a, x in cast if x in CD)
    print(f"| {s} +{lv} | {nm.replace('The ', '')} | {(o - t0) / 1000:.0f} | {(z - o) / 1000:.0f} | {r or 'open'} | {100 * hp[1] / hp[0] if hp and hp[0] and hp[1] is not None else -1:.0f} | {dm / 60000:.0f} | {' '.join(bl) or '-'} | {fd} | {w} / {' '.join(f'{k} {v}' for k, v in al.items())} |")
